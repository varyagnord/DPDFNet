# DPDFNet 2 CPU release source

Use this source set for model 2, plain AVX2/FMA. The shared
library keeps the package ABI and runtime capability checks.

## Rebuild

```sh
python3 optimized_inference/tools/build.py \
  --build-dir build-dpdfnet-cpu \
  --jobs 4 \
  --no-pgo \
  --cmake-arg=-DDPDF_BUILD_KERNEL_BENCHMARKS:BOOL=OFF \
  --cmake-arg=-DDPDF_ENABLE_AVX512F_GATES:BOOL=OFF \
  --cmake-arg=-DDPDF_ENABLE_AVX_VNNI:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_CONV3:BOOL=ON \
  --cmake-arg=-DDPDF_LAB_CONV3_WIDE:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_DEPTHWISE_WIDE:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_DF_TEMPORAL:BOOL=ON \
  --cmake-arg=-DDPDF_LAB_DF_TEMPORAL_WIDE:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_K256_EVEX:BOOL=OFF \
  --cmake-arg=-DDPDF_LAB_SKIP_FUSION:BOOL=ON \
  --cmake-arg=-DDPDF_LAB_WIDE_PAIR:BOOL=OFF
```

The release artifact was validated with the original model and its
checked weights. Its SHA-256 is `312324496c258cd05d8edd36eefc553cab4d9b47aeb966e607a9c3156d2feeb1`.
