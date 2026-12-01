cmake_minimum_required(VERSION 3.18)
project(DPDFNet VERSION 1.0.0 LANGUAGES C ASM)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64")
  message(FATAL_ERROR "The optimized assembly runtime currently supports Linux x86-64.")
endif()
if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
  message(FATAL_ERROR "This release is validated with GCC; use GCC for the supported build.")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
option(BUILD_SHARED_LIBS "Build shared runtime" ON)
option(DPDF_SANITIZE "Enable address and undefined-behavior sanitizers" OFF)
option(DPDF_BUILD_KERNEL_BENCHMARKS "Build private hot-kernel measurement tools" OFF)
set(DPDF_PGO_MODE "OFF" CACHE STRING "Model-8 profile mode: OFF, GENERATE, USE")
set_property(CACHE DPDF_PGO_MODE PROPERTY STRINGS OFF GENERATE USE)
set(DPDF_PROFILE_DIR "${CMAKE_BINARY_DIR}/profiles" CACHE PATH "GCC profile directory")
if(NOT DPDF_PGO_MODE MATCHES "^(OFF|GENERATE|USE)$")
  message(FATAL_ERROR "Invalid DPDF_PGO_MODE")
endif()
if(DPDF_SANITIZE AND NOT DPDF_PGO_MODE STREQUAL "OFF")
  message(FATAL_ERROR "Use a separate non-PGO build for sanitizers.")
endif()
function(dpdf_compile target)
  target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:C>:-Wall;-Wextra;-Werror;-ffp-contract=off>)
  if(DPDF_SANITIZE)
    target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:C>:-fsanitize=address,undefined;-fno-omit-frame-pointer>)
    target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    # Non-PIE test executables avoid intermittent GCC ASan shadow-map startup
    # collisions on high-ASLR Linux/WSL hosts; the shared runtime remains PIC.
    get_target_property(kind ${target} TYPE)
    if(kind STREQUAL "EXECUTABLE")
      target_compile_options(${target} PRIVATE -fno-pie)
      target_link_options(${target} PRIVATE -no-pie)
    endif()
  endif()
endfunction()
# Keep AVX-VNNI optional both at build time and at model initialization.
# Baseline objects must remain executable on AVX2/FMA CPUs without VNNI.
option(DPDF_ENABLE_AVX_VNNI "Build runtime-dispatched AVX-VNNI kernels" ON)
option(DPDF_LAB_WIDE_PAIR "Private single packed-pair experiment" ON)
option(DPDF_LAB_CONV3 "Private exact three-tap row" ON)
option(DPDF_LAB_DEPTHWISE_WIDE "Private exact AVX-512F depthwise taps" ON)

option(DPDF_LAB_DF_TEMPORAL "Private frame-major temporal convolution" ON)
option(DPDF_LAB_DF_TEMPORAL_WIDE "Private sixteen-lane temporal convolution" ON)
option(DPDF_LAB_SKIP_FUSION "Private decoder skip arithmetic fusion" ON)
option(DPDF_LAB_CONV3_WIDE "Private sixteen-lane three-tap row" ON)
option(DPDF_ENABLE_AVX512F_GATES "Build the runtime-dispatched AVX-512F GRU gate" ON)
# Retired experiment settings must fail rather than silently build the baseline.
foreach(retired IN ITEMS DPDF_ENABLE_QUANTIZE4_REFINEMENT DPDF_ENABLE_VNNI_QUANTIZE4)
  if(DEFINED ${retired})
    message(FATAL_ERROR "${retired} was removed; clear it from the cache. Research requires its frozen source archive.")
  endif()
endforeach()
include(CheckCSourceCompiles)
include(CMakePushCheckState)
option(DPDF_LAB_K256_EVEX "Private model-2 EVEX K256 row study" OFF)
if(DPDF_LAB_K256_EVEX)
  check_c_source_compiles([=[
    __attribute__((target("avx512f,avx512vnni"), noinline))
    static void stripe_probe(void) {
      __asm__ volatile ("vpdpbusd %%zmm0, %%zmm1, %%zmm2" ::: "zmm2");
    }
    int main(void) {
      if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vnni"))
        stripe_probe();
      return 0;
    }]=] DPDF_COMPILER_HAS_K256_EVEX)
endif()

if(DPDF_ENABLE_AVX512F_GATES OR (DPDF_LAB_CONV3 AND DPDF_LAB_CONV3_WIDE) OR (DPDF_LAB_DF_TEMPORAL AND DPDF_LAB_DF_TEMPORAL_WIDE))
  cmake_push_check_state(RESET)
  check_c_source_compiles("#include <immintrin.h>
    __attribute__((target(\"avx512f\"))) void gate(float *p) {
      __m512 x = _mm512_loadu_ps(p);
      _mm512_storeu_ps(p, _mm512_roundscale_ps(x, 8));
    }
    int main(void) { float data[16] = {0};
      if (__builtin_cpu_supports(\"avx512f\")) gate(data);
      return 0; }"
    DPDF_COMPILER_HAS_AVX512F_GATES)
  cmake_pop_check_state()
endif()
if(DPDF_ENABLE_AVX_VNNI)
  cmake_push_check_state(RESET)
  set(CMAKE_REQUIRED_FLAGS "-mavx2 -mfma -mavxvnni")
  check_c_source_compiles("#include <immintrin.h>
    int main(void) { __m256i x = _mm256_set1_epi32(__builtin_cpu_supports(\"avxvnni\"));
      x = _mm256_dpbusd_avx_epi32(x, x, x);
      return __builtin_cpu_supports(\"avxvnni\") + _mm256_extract_epi32(x, 0); }"
    DPDF_COMPILER_HAS_AVX_VNNI)
  cmake_pop_check_state()
endif()
foreach(size IN ITEMS 2 8)
  set(model_dir "${CMAKE_CURRENT_SOURCE_DIR}/src/models/dpdfnet${size}_48khz_hr")
  add_library(backend${size} OBJECT src/model_backend.c
    ${model_dir}/generated_model.c src/common/full_ops.c
    src/common/dpdf_dprnn.c src/common/avx2.c src/common/int8.c
    src/common/extended_ops.c src/common/fp16.c
    src/common/qdot64_fixed_avx2.S src/common/qdot4pair_fixed_avx2.S
    ${model_dir}/qaffine64_fused_avx2.S)
  target_include_directories(backend${size} PRIVATE include src src/private)
  target_compile_definitions(backend${size} PRIVATE DPDF_MODEL_SIZE=${size}
    DPDF_X86_DISPATCH DPDF_QASM64 DPDF_QFUSED64 DPDF_QPAIR_FIXED)
  if(size EQUAL 2)
    target_compile_definitions(backend2 PRIVATE DPDF_LAB_QPACK_W7_AVX2)
  endif()
  if(size EQUAL 2)
    target_compile_definitions(backend2 PRIVATE DPDF_LAB_DENSE_STRIPE_INIT)
  endif()

  if(DPDF_LAB_DF_TEMPORAL AND size EQUAL 2)
    target_sources(backend${size} PRIVATE src/common/df_temporal_avx2.c)
    target_compile_definitions(backend${size} PRIVATE DPDF_LAB_DF_TEMPORAL)
    if(DPDF_LAB_DF_TEMPORAL_WIDE AND DPDF_COMPILER_HAS_AVX512F_GATES)
      target_sources(backend${size} PRIVATE src/common/df_temporal_avx512f.c)
      target_compile_definitions(backend${size} PRIVATE DPDF_LAB_DF_TEMPORAL_WIDE)
    endif()
  endif()

  if(DPDF_LAB_SKIP_FUSION AND size EQUAL 2)
    target_sources(backend${size} PRIVATE src/common/fused_skip_avx2.c)
    target_compile_definitions(backend${size} PRIVATE DPDF_LAB_SKIP_FUSION)
  endif()

  if(DPDF_LAB_CONV3)
    target_sources(backend${size} PRIVATE src/common/conv3_avx2.c src/common/conv3_edges.c)
    target_compile_definitions(backend${size} PRIVATE DPDF_LAB_CONV3)
    if(DPDF_LAB_CONV3_WIDE AND DPDF_COMPILER_HAS_AVX512F_GATES)
      target_sources(backend${size} PRIVATE src/common/conv3_avx512f.c)
      target_compile_definitions(backend${size} PRIVATE DPDF_LAB_CONV3_WIDE)
    endif()
  endif()

  if(DPDF_LAB_WIDE_PAIR)
    target_sources(backend${size} PRIVATE src/common/dpdf_qaffine4pair64_packed512.S)
    target_compile_definitions(backend${size} PRIVATE DPDF_LAB_WIDE_PAIR)
  endif()
  target_compile_options(backend${size} PRIVATE
    -include "${CMAKE_CURRENT_SOURCE_DIR}/src/private/namespace${size}.h"
    $<$<COMPILE_LANGUAGE:C>:-fvisibility=hidden>)
  if(size EQUAL 2)
    target_sources(backend2 PRIVATE ${model_dir}/qaffine256_fused_avx2.S
      ${model_dir}/qaffine4pair64_fused_avx2.S)
    target_compile_definitions(backend2 PRIVATE DPDF_QFUSED256 DPDF_QPAIR_FUSED64)
  endif()

  if(size EQUAL 2)
    target_sources(backend2 PRIVATE ${model_dir}/qaffine256_stripe_avx2.S)
    target_compile_definitions(backend2 PRIVATE DPDF_MODEL2_K256_STRIPE)
    if(DPDF_ENABLE_AVX_VNNI AND DPDF_COMPILER_HAS_AVX_VNNI)
      target_sources(backend2 PRIVATE ${model_dir}/qaffine256_stripe_vnni.S)
    endif()
    if(DPDF_LAB_K256_EVEX AND DPDF_COMPILER_HAS_K256_EVEX)
      target_sources(backend2 PRIVATE ${model_dir}/qaffine256_stripe_evex.S)
      target_compile_definitions(backend2 PRIVATE DPDF_HAS_K256_EVEX)
    endif()
  endif()
  if(DPDF_ENABLE_AVX_VNNI AND DPDF_COMPILER_HAS_AVX_VNNI)
    target_compile_definitions(backend${size} PRIVATE DPDF_HAS_AVX_VNNI)
    target_sources(backend${size} PRIVATE src/common/int8_vnni.c
      src/common/qdot64_fixed_vnni.S src/common/qdot4pair_fixed_vnni.S
      ${model_dir}/qaffine64_fused_vnni.S)
    if(size EQUAL 2)
      target_sources(backend2 PRIVATE ${model_dir}/qaffine256_fused_vnni.S
        ${model_dir}/qaffine4pair64_fused_vnni.S)
    endif()
  endif()
  if(DPDF_ENABLE_AVX512F_GATES AND DPDF_COMPILER_HAS_AVX512F_GATES)
    target_compile_definitions(backend${size} PRIVATE DPDF_HAS_AVX512F_GATES)
    target_sources(backend${size} PRIVATE src/common/gates_avx512f.c)
  endif()
  if(size EQUAL 8)
    target_sources(backend8 PRIVATE src/models/dpdfnet2_48khz_hr/qaffine4pair64_fused_avx2.S)
    target_compile_definitions(backend8 PRIVATE DPDF_QBATCH_FUSED64_AVX2)
    if(DPDF_ENABLE_AVX_VNNI AND DPDF_COMPILER_HAS_AVX_VNNI)
      target_compile_definitions(backend8 PRIVATE DPDF_MODEL8_VNNI_FUSION)
      target_sources(backend8 PRIVATE src/models/dpdfnet2_48khz_hr/qaffine4pair64_fused_vnni.S)
    endif()
  endif()
  target_compile_options(backend${size} PRIVATE $<$<COMPILE_LANGUAGE:C>:-fno-math-errno>)
  # Only model 8 had a confirmed incremental branch-alignment benefit.
  if(size EQUAL 8)
    target_compile_options(backend${size} PRIVATE -Wa,-mbranches-within-32B-boundaries)
  endif()
  if(size EQUAL 2)
    target_sources(backend${size} PRIVATE src/common/depthwise_shared_avx2.c)
    target_compile_definitions(backend${size} PRIVATE DPDF_LAB_DEPTHWISE_SHARED)
    if(DPDF_LAB_DEPTHWISE_WIDE AND DPDF_COMPILER_HAS_AVX512F_GATES)
      target_sources(backend${size} PRIVATE src/common/depthwise_shared_avx512f.c)
      target_compile_definitions(backend${size} PRIVATE DPDF_LAB_DEPTHWISE_WIDE)
    endif()
  endif()
  dpdf_compile(backend${size})
endforeach()
set_source_files_properties(src/common/avx2.c src/common/int8.c PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
set_source_files_properties(src/common/depthwise_shared_avx2.c PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma;-mno-avx512f")
set_source_files_properties(src/common/depthwise_shared_avx512f.c PROPERTIES
  COMPILE_OPTIONS "-mavx2;-mfma;-mavx512f;-mno-avx512vl;-mno-avx512dq;-mno-avx512bw;-mno-avx512vnni")

set_source_files_properties(src/common/df_temporal_avx2.c
  PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma;-mno-avx512f")
set_source_files_properties(src/common/df_temporal_avx512f.c
  PROPERTIES COMPILE_OPTIONS "-mavx512f;-mfma;-mno-avx512vl;-mno-avx512bw;-mno-avx512dq")
set_source_files_properties(src/common/fused_skip_avx2.c PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma;-mno-avx512f")

set_source_files_properties(src/common/conv3_avx2.c src/common/conv3_edges.c PROPERTIES
  COMPILE_OPTIONS "-mavx2;-mfma;-mno-avx512f")
set_source_files_properties(src/common/conv3_avx512f.c PROPERTIES
  COMPILE_OPTIONS "-mavx2;-mfma;-mavx512f;-mno-avx512vl;-mno-avx512bw;-mno-avx512dq")
set_source_files_properties(src/common/int8_vnni.c PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma;-mavxvnni")
set_source_files_properties(src/common/fp16.c PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma;-mf16c")
# Preserve the accepted VNNI machine code when aligning the AVX2/common backend.
# GNU as source options follow target options; boundary=0 cancels only the
# extra branch-boundary padding, leaving the existing assembly alignment.
set_property(SOURCE src/common/int8_vnni.c
  src/common/qdot64_fixed_vnni.S src/common/qdot4pair_fixed_vnni.S
  src/models/dpdfnet2_48khz_hr/qaffine64_fused_vnni.S
  src/models/dpdfnet2_48khz_hr/qaffine256_fused_vnni.S
  src/models/dpdfnet2_48khz_hr/qaffine4pair64_fused_vnni.S
  src/models/dpdfnet8_48khz_hr/qaffine64_fused_vnni.S
  APPEND PROPERTY COMPILE_OPTIONS -Wa,-malign-branch-boundary=0)

add_library(dpdfnet src/runtime.c $<TARGET_OBJECTS:backend2> $<TARGET_OBJECTS:backend8>)
add_library(DPDFNet::dpdfnet ALIAS dpdfnet)
target_include_directories(dpdfnet PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_compile_options(dpdfnet PRIVATE -fvisibility=hidden)
target_link_libraries(dpdfnet PRIVATE m)
set_target_properties(dpdfnet PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
if(BUILD_SHARED_LIBS)
  target_link_options(dpdfnet PRIVATE "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/exports.map")
  set_property(TARGET dpdfnet APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/exports.map")
endif()
dpdf_compile(dpdfnet)
if(DPDF_PGO_MODE STREQUAL "GENERATE")
  target_compile_options(backend8 PRIVATE $<$<COMPILE_LANGUAGE:C>:-fprofile-generate=${DPDF_PROFILE_DIR}>)
  target_link_options(dpdfnet PRIVATE -fprofile-generate=${DPDF_PROFILE_DIR})
  if(NOT BUILD_SHARED_LIBS)
    # Static archives do not link themselves: their consumers need libgcov
    # while generating the profile. The USE/OFF release builds do not inherit it.
    target_link_options(dpdfnet INTERFACE -fprofile-generate=${DPDF_PROFILE_DIR})
  endif()
elseif(DPDF_PGO_MODE STREQUAL "USE")
  target_compile_options(backend8 PRIVATE $<$<COMPILE_LANGUAGE:C>:-fprofile-use=${DPDF_PROFILE_DIR};-Werror=missing-profile;-Werror=coverage-mismatch>)
endif()
foreach(pair IN ITEMS "dpdfnet_train;tools/train.c" "dpdfnet_benchmark;benchmarks/benchmark.c" "process_spectrum;examples/process_spectrum.c")
  list(GET pair 0 target)
  list(GET pair 1 source)
  add_executable(${target} ${source})
  target_link_libraries(${target} PRIVATE dpdfnet m)
  dpdf_compile(${target})
endforeach()
if(DPDF_ENABLE_AVX512F_GATES AND DPDF_COMPILER_HAS_AVX512F_GATES)
  target_compile_definitions(dpdfnet_train PRIVATE DPDF_TRAIN_AVX512F_GATES)
endif()
include(CTest)
if(BUILD_TESTING)
  # Compare batched quantization directly with the ordered per-row algorithm.
  # Private implementation is included only in this standalone oracle target.
  add_executable(quantize4_contract tests/quantize4_contract.c)
  target_include_directories(quantize4_contract PRIVATE include src/private)
  target_compile_definitions(quantize4_contract PRIVATE DPDF_MODEL_SIZE=2 DPDF_X86_DISPATCH)
  target_compile_options(quantize4_contract PRIVATE -mavx2 -mfma -frounding-math)
  target_link_libraries(quantize4_contract PRIVATE m)
  dpdf_compile(quantize4_contract)
  add_test(NAME quantize4_contract COMMAND quantize4_contract)
  add_executable(public_contract tests/public_contract.c)
  target_link_libraries(public_contract PRIVATE dpdfnet m)
  if(DPDF_LAB_WIDE_PAIR)
    target_compile_definitions(public_contract PRIVATE DPDF_LAB_WIDE_PAIR)
  endif()
  dpdf_compile(public_contract)
  add_test(NAME public_contract COMMAND public_contract
    "${CMAKE_CURRENT_SOURCE_DIR}/models/dpdfnet2_48khz_hr/weights.f32"
    "${CMAKE_CURRENT_SOURCE_DIR}/models/dpdfnet8_48khz_hr/weights.f32")
  add_executable(cpu_contract tests/cpu_contract.c)
  target_link_libraries(cpu_contract PRIVATE dpdfnet)
  dpdf_compile(cpu_contract)
  add_test(NAME cpu_contract COMMAND cpu_contract 1)
  find_package(Threads REQUIRED)
  add_executable(concurrency_contract tests/concurrency_contract.c)
  target_link_libraries(concurrency_contract PRIVATE dpdfnet m Threads::Threads)
  dpdf_compile(concurrency_contract)
  add_test(NAME concurrency_contract COMMAND concurrency_contract
    "${CMAKE_CURRENT_SOURCE_DIR}/models/dpdfnet2_48khz_hr/weights.f32"
    "${CMAKE_CURRENT_SOURCE_DIR}/models/dpdfnet8_48khz_hr/weights.f32")
  foreach(size IN ITEMS 2 8)
    foreach(test IN ITEMS full_contract extended_contract layout_contract generated_gru_contract
        conv_helpers_contract depthwise_contract int8_contract int8_dispatch_contract fused_contract pair_contract cm_contract)
      set(target "model${size}_${test}")
      add_executable(${target} tests/${test}.c $<TARGET_OBJECTS:backend${size}>)
      target_include_directories(${target} PRIVATE include src src/private)
      target_compile_options(${target} PRIVATE
        -include "${CMAKE_CURRENT_SOURCE_DIR}/src/private/namespace${size}.h" -frounding-math)
      target_compile_definitions(${target} PRIVATE DPDF_X86_DISPATCH DPDF_CONV_PAIR)
      if(DPDF_ENABLE_AVX_VNNI AND DPDF_COMPILER_HAS_AVX_VNNI)
        target_compile_definitions(${target} PRIVATE DPDF_HAS_AVX_VNNI)
      endif()
      target_link_libraries(${target} PRIVATE m)
      if(DPDF_PGO_MODE STREQUAL "GENERATE" AND size EQUAL 8)
        target_link_options(${target} PRIVATE -fprofile-generate=${DPDF_PROFILE_DIR})
      endif()
      dpdf_compile(${target})
      add_test(NAME ${target} COMMAND ${target} "${CMAKE_CURRENT_SOURCE_DIR}/models/dpdfnet${size}_48khz_hr/weights.f32")
      if(test STREQUAL "int8_contract" OR test STREQUAL "cm_contract")
        set_tests_properties(${target} PROPERTIES SKIP_RETURN_CODE 77)
      endif()
    endforeach()
  endforeach()
  # Scalar reference must retain its ordered multiply/add operations.
  set_source_files_properties(tests/depthwise_contract.c PROPERTIES COMPILE_OPTIONS "-fno-tree-vectorize")
  if(BUILD_SHARED_LIBS)
    add_executable(compare_stream tests/compare_stream.c)
    target_include_directories(compare_stream PRIVATE include)
    target_link_libraries(compare_stream PRIVATE ${CMAKE_DL_LIBS} m)
    dpdf_compile(compare_stream)
    add_library(stream_fault SHARED tests/stream_fault.c)
    target_include_directories(stream_fault PRIVATE include)
    target_link_libraries(stream_fault PRIVATE ${CMAKE_DL_LIBS})
    dpdf_compile(stream_fault)
  endif()
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(NAME vnni_isa_parser COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/vnni_isa_parser_test.py")
    add_test(NAME benchmark_lab COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/bench_lab_test.py")
    add_test(NAME benchmark_pmu COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/pmu_test.py")
    add_test(NAME benchmark_telemetry COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/telemetry_test.py")
    add_test(NAME benchmark_acceptance COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/acceptance_test.py")
    add_library(benchmark_audio_clock SHARED tools/bench_lab/audio_clock.c)
    target_compile_options(benchmark_audio_clock PRIVATE -Wall -Wextra -Werror)
    add_test(NAME benchmark_audio COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_lab_test.py")
    add_test(NAME benchmark_statistics COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/benchmark_statistics_test.py")
    if(BUILD_SHARED_LIBS)
      add_test(NAME stream_comparator COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_comparator_test.py"
        --runner "$<TARGET_FILE:compare_stream>" --baseline "$<TARGET_FILE:dpdfnet>"
        --fault "$<TARGET_FILE:stream_fault>"
        --weights "${CMAKE_CURRENT_SOURCE_DIR}/models/dpdfnet2_48khz_hr/weights.f32")
    endif()
  endif()
  foreach(test IN ITEMS wide_contract pair_fused_contract)
    add_executable(model2_${test} tests/${test}.c $<TARGET_OBJECTS:backend2>)
    target_include_directories(model2_${test} PRIVATE include src src/private)
    target_compile_options(model2_${test} PRIVATE
      -include "${CMAKE_CURRENT_SOURCE_DIR}/src/private/namespace2.h" -frounding-math -fno-tree-vectorize)
    target_link_libraries(model2_${test} PRIVATE m)
    dpdf_compile(model2_${test})
    add_test(NAME model2_${test} COMMAND model2_${test})
  endforeach()
  get_target_property(backend8_definitions backend8 COMPILE_DEFINITIONS)
  if("DPDF_QBATCH_FUSED64_AVX2" IN_LIST backend8_definitions)
    add_executable(model8_pair_fused_contract tests/pair_fused_contract.c $<TARGET_OBJECTS:backend8>)
    target_include_directories(model8_pair_fused_contract PRIVATE include src src/private)
    target_compile_options(model8_pair_fused_contract PRIVATE
      -include "${CMAKE_CURRENT_SOURCE_DIR}/src/private/namespace8.h" -frounding-math -fno-tree-vectorize)
    target_link_libraries(model8_pair_fused_contract PRIVATE m)
    if(DPDF_PGO_MODE STREQUAL "GENERATE")
      target_link_options(model8_pair_fused_contract PRIVATE -fprofile-generate=${DPDF_PROFILE_DIR})
    endif()
    dpdf_compile(model8_pair_fused_contract)
    add_test(NAME model8_pair_fused_contract COMMAND model8_pair_fused_contract)
  endif()
  # Reuse the guarded scalar assembly oracles for each VNNI specialization.
  if(DPDF_ENABLE_AVX_VNNI AND DPDF_COMPILER_HAS_AVX_VNNI)
    foreach(size IN ITEMS 2 8)
      set(vnni_contracts fused_contract pair_contract cm_contract)
      if(size EQUAL 2)
        list(APPEND vnni_contracts wide_contract pair_fused_contract)
      else()
        list(APPEND vnni_contracts pair_fused_contract)
      endif()
      foreach(test IN LISTS vnni_contracts)
        set(target "model${size}_${test}_vnni")
        add_executable(${target} tests/${test}.c $<TARGET_OBJECTS:backend${size}>)
        target_include_directories(${target} PRIVATE include src src/private)
        target_compile_options(${target} PRIVATE
          -include "${CMAKE_CURRENT_SOURCE_DIR}/src/private/namespace${size}.h"
          "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/src/private/int8_vnni_aliases.h\""
          -frounding-math -fno-tree-vectorize)
        target_compile_definitions(${target} PRIVATE DPDF_TEST_AVX_VNNI)
        if(test STREQUAL "cm_contract")
          target_compile_definitions(${target} PRIVATE DPDF_X86_DISPATCH DPDF_HAS_AVX_VNNI)
        endif()
        target_link_libraries(${target} PRIVATE m)
        if(DPDF_PGO_MODE STREQUAL "GENERATE" AND size EQUAL 8)
          target_link_options(${target} PRIVATE -fprofile-generate=${DPDF_PROFILE_DIR})
        endif()
        dpdf_compile(${target})
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES SKIP_RETURN_CODE 77)
      endforeach()
    endforeach()
  endif()
  if(Python3_Interpreter_FOUND)
    set(dpdf_isa_arguments)
    if(DPDF_LAB_WIDE_PAIR)
      list(APPEND dpdf_isa_arguments --wide-pair)
    endif()
    if(NOT (DPDF_ENABLE_AVX_VNNI AND DPDF_COMPILER_HAS_AVX_VNNI))
      list(APPEND dpdf_isa_arguments --no-vnni)
    endif()
    if(DPDF_ENABLE_AVX512F_GATES AND DPDF_COMPILER_HAS_AVX512F_GATES)
      list(APPEND dpdf_isa_arguments --avx512f-gates)
    endif()
    add_test(NAME vnni_isa_contract COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/vnni_isa_contract.py" "${CMAKE_OBJDUMP}"
      ${dpdf_isa_arguments}
      $<TARGET_OBJECTS:backend2> $<TARGET_OBJECTS:backend8>
      COMMAND_EXPAND_LISTS)
  endif()
  get_property(tests DIRECTORY PROPERTY TESTS)
  set_tests_properties(${tests} PROPERTIES TIMEOUT 120
    ENVIRONMENT "ASAN_OPTIONS=halt_on_error=1:abort_on_error=1:handle_segv=0;UBSAN_OPTIONS=halt_on_error=1")
  if(Python3_Interpreter_FOUND)
    set_property(TEST benchmark_audio APPEND PROPERTY ENVIRONMENT
      "DPDF_AUDIO_CLOCK=$<TARGET_FILE:benchmark_audio_clock>"
      "DPDF_AUDIO_TEST_LIBRARY=$<TARGET_FILE:dpdfnet>")
    if(DPDF_SANITIZE)
      set_property(TEST benchmark_audio APPEND PROPERTY ENVIRONMENT "DPDF_AUDIO_SKIP_NUMERICS=1")
    endif()
  endif()
endif()
if(DPDF_BUILD_KERNEL_BENCHMARKS)
  foreach(size IN ITEMS 2 8)
    add_executable(kernel_benchmark${size} benchmarks/kernels.c $<TARGET_OBJECTS:backend${size}>)
    target_include_directories(kernel_benchmark${size} PRIVATE include src/private)
    target_compile_options(kernel_benchmark${size} PRIVATE
      -include "${CMAKE_CURRENT_SOURCE_DIR}/src/private/namespace${size}.h")
    target_compile_definitions(kernel_benchmark${size} PRIVATE DPDF_X86_DISPATCH)
    target_link_libraries(kernel_benchmark${size} PRIVATE m)
    if(DPDF_PGO_MODE STREQUAL "GENERATE" AND size EQUAL 8)
      target_link_options(kernel_benchmark${size} PRIVATE -fprofile-generate=${DPDF_PROFILE_DIR})
    endif()
    dpdf_compile(kernel_benchmark${size})
  endforeach()
endif()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS dpdfnet EXPORT DPDFNetTargets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES include/dpdfnet.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY models/ DESTINATION ${CMAKE_INSTALL_DATADIR}/dpdfnet/models)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/dpdfnet)
configure_package_config_file(cmake/DPDFNetConfig.cmake.in
  "${CMAKE_CURRENT_BINARY_DIR}/DPDFNetConfig.cmake"
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DPDFNet)
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/DPDFNetConfigVersion.cmake"
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(EXPORT DPDFNetTargets NAMESPACE DPDFNet:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DPDFNet)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/DPDFNetConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/DPDFNetConfigVersion.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DPDFNet)
