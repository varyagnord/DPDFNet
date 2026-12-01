# DPDFNet 8 CPU release source

Use this source set for model 8, AVX-VNNI on compatible CPUs. The shared
library keeps the package ABI and runtime capability checks.

## Rebuild

```sh
python3 optimized_inference/tools/build.py \
  --build-dir build-dpdfnet-cpu \
  --jobs 4 \
  --cmake-arg=-DDPDF_BUILD_KERNEL_BENCHMARKS:BOOL=OFF \
  --cmake-arg=-DDPDF_ENABLE_AVX512F_GATES:BOOL=OFF \
  --cmake-arg=-DDPDF_ENABLE_AVX_VNNI:BOOL=ON \
  --cmake-arg=-DDPDF_LAB_CONV3:BOOL=ON \
  --cmake-arg=-DDPDF_LAB_CONV3_WIDE:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_DEPTHWISE_WIDE:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_WIDE_PAIR:BOOL=OFF
```

The release artifact was validated with the original model and its
checked weights. Its SHA-256 is `eee7333d2f594d6ad878de4f364f72971223d7f8bfb63eab4e4b371274e26f5c`.
