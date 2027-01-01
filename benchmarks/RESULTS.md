# Image Voyager — standalone CPU pipeline benchmark

- Source commit: `8e7b1be8bcca8022a3d8a0e5aa562074cb7e55e1` (GUI source mirrored, not modified)
- Linux; AMD EPYC 9V74 80-Core Processor; GNU 14.2.0; Release
- OpenCV 4.10.0; 9 OpenCV threads; CPU Mat operations
- 20 warmups + 200 timed trials per operation and resolution; seed `0x1A6E2026`.
- Steady clock; nearest-rank percentiles; effective FPS = 1000 / mean latency (serial throughput, not GUI frame rate).
- Includes history clone and core transformation; excludes Qt, event latency, disk I/O, source preparation, and state destruction.
- Each timed call begins with a valid independent image and previous snapshot; undo/redo start with a valid populated stack.

## 1280 x 720

| Operation | Parameters | Mean ms | P50 ms | P95 ms | P99 ms | Effective FPS |
|---|---|---:|---:|---:|---:|---:|
| Gaussian blur | 31 x 31, sigma=0 | 8.872 | 7.887 | 16.668 | 23.749 | 112.716 |
| Center crop | half width, half height | 0.120 | 0.085 | 0.276 | 0.366 | 8362.197 |
| Grayscale | BGR -> gray -> RGB | 1.319 | 0.784 | 3.388 | 6.748 | 757.981 |
| Horizontal flip | flipCode=1 | 0.778 | 0.658 | 1.200 | 2.412 | 1284.938 |
| Vertical flip | flipCode=0 | 0.186 | 0.139 | 0.356 | 0.537 | 5379.596 |
| HSV saturation | slider=75 (1.5x) | 3.481 | 3.092 | 6.298 | 10.194 | 287.242 |
| HSV hue | slider=20 | 5.502 | 4.433 | 12.903 | 26.008 | 181.736 |
| Brightness | slider=25 | 0.832 | 0.608 | 2.241 | 2.734 | 1202.636 |
| Invert | bitwise_not | 0.194 | 0.146 | 0.431 | 0.577 | 5142.602 |
| Gradient | slider=70 | 3.791 | 3.142 | 7.647 | 10.264 | 263.750 |
| Undo | one valid previous state | 0.217 | 0.142 | 0.456 | 1.409 | 4615.212 |
| Redo | one valid next state | 0.268 | 0.152 | 0.806 | 1.685 | 3724.896 |

## 1920 x 1080

| Operation | Parameters | Mean ms | P50 ms | P95 ms | P99 ms | Effective FPS |
|---|---|---:|---:|---:|---:|---:|
| Gaussian blur | 31 x 31, sigma=0 | 28.053 | 24.142 | 52.351 | 84.174 | 35.647 |
| Center crop | half width, half height | 4.108 | 3.323 | 8.002 | 12.786 | 243.432 |
| Grayscale | BGR -> gray -> RGB | 5.922 | 4.928 | 10.946 | 20.080 | 168.871 |
| Horizontal flip | flipCode=1 | 6.063 | 5.392 | 9.139 | 14.365 | 164.946 |
| Vertical flip | flipCode=0 | 3.969 | 3.600 | 6.304 | 8.717 | 251.973 |
| HSV saturation | slider=75 (1.5x) | 11.284 | 9.543 | 24.162 | 32.474 | 88.620 |
| HSV hue | slider=20 | 11.225 | 9.278 | 23.011 | 34.574 | 89.088 |
| Brightness | slider=25 | 7.230 | 6.462 | 10.874 | 18.904 | 138.317 |
| Invert | bitwise_not | 3.956 | 3.327 | 6.872 | 10.335 | 252.752 |
| Gradient | slider=70 | 12.614 | 11.837 | 18.096 | 20.963 | 79.279 |
| Undo | one valid previous state | 4.256 | 3.852 | 6.376 | 13.386 | 234.941 |
| Redo | one valid next state | 3.806 | 3.432 | 5.609 | 7.707 | 262.730 |

## 3840 x 2160

| Operation | Parameters | Mean ms | P50 ms | P95 ms | P99 ms | Effective FPS |
|---|---|---:|---:|---:|---:|---:|
| Gaussian blur | 31 x 31, sigma=0 | 90.224 | 78.715 | 161.449 | 237.520 | 11.083 |
| Center crop | half width, half height | 13.502 | 11.708 | 21.238 | 46.609 | 74.063 |
| Grayscale | BGR -> gray -> RGB | 19.824 | 16.275 | 40.472 | 57.499 | 50.444 |
| Horizontal flip | flipCode=1 | 24.526 | 22.597 | 34.458 | 64.409 | 40.774 |
| Vertical flip | flipCode=0 | 16.012 | 14.939 | 21.705 | 37.604 | 62.454 |
| HSV saturation | slider=75 (1.5x) | 38.645 | 34.422 | 61.973 | 111.169 | 25.877 |
| HSV hue | slider=20 | 30.956 | 28.435 | 47.044 | 81.161 | 32.304 |
| Brightness | slider=25 | 28.360 | 27.705 | 36.899 | 39.287 | 35.262 |
| Invert | bitwise_not | 15.238 | 13.172 | 25.838 | 34.593 | 65.625 |
| Gradient | slider=70 | 50.022 | 46.954 | 68.111 | 111.056 | 19.991 |
| Undo | one valid previous state | 15.771 | 13.882 | 22.908 | 49.581 | 63.406 |
| Redo | one valid next state | 13.196 | 11.693 | 17.689 | 29.704 | 75.780 |

## Undo/redo memory (1080p)

25 consecutive brightness operations (values 1–25), then 25 undo, 25 redo, and a branch edit. Stack pixel payload is exact (MB = 1,000,000 bytes); excludes container/header/allocator overhead and active image buffers. RSS is whole-process working set, not stack-only memory; allocator reuse may prevent RSS dropping. Baseline is immediately after fresh load. All 78 samples are in results.json.

| Phase | Step | Undo entries | Redo entries | Empty entries | Undo MB | Redo MB | Total MB | Growth MB | RSS MB | RSS growth MB | Empty current image |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| loaded | 0 | 1 | 0 | 0 | 6.221 | 0.000 | 6.221 | 0.000 | 25.670 | 0.000 | no |
| edit | 1 | 2 | 0 | 1 | 6.221 | 0.000 | 6.221 | 0.000 | 32.031 | 6.361 | no |
| edit | 5 | 6 | 0 | 1 | 31.104 | 0.000 | 31.104 | 24.883 | 69.345 | 43.676 | no |
| edit | 10 | 11 | 0 | 1 | 62.208 | 0.000 | 62.208 | 55.987 | 100.450 | 74.781 | no |
| edit | 15 | 16 | 0 | 1 | 93.312 | 0.000 | 93.312 | 87.091 | 131.555 | 105.886 | no |
| edit | 20 | 21 | 0 | 1 | 124.416 | 0.000 | 124.416 | 118.195 | 162.660 | 136.991 | no |
| edit | 25 | 26 | 0 | 1 | 155.520 | 0.000 | 155.520 | 149.299 | 193.765 | 168.096 | no |
| undo | 1 | 25 | 1 | 1 | 149.299 | 6.221 | 155.520 | 149.299 | 187.544 | 161.874 | no |
| undo | 5 | 21 | 5 | 1 | 124.416 | 31.104 | 155.520 | 149.299 | 193.765 | 168.096 | no |
| undo | 10 | 16 | 10 | 1 | 93.312 | 62.208 | 155.520 | 149.299 | 193.765 | 168.096 | no |
| undo | 15 | 11 | 15 | 1 | 62.208 | 93.312 | 155.520 | 149.299 | 193.765 | 168.096 | no |
| undo | 20 | 6 | 20 | 1 | 31.104 | 124.416 | 155.520 | 149.299 | 193.765 | 168.096 | no |
| undo | 25 | 1 | 25 | 0 | 6.221 | 155.520 | 161.741 | 155.520 | 187.544 | 161.874 | yes |
| redo | 1 | 1 | 24 | 0 | 6.221 | 149.299 | 155.520 | 149.299 | 187.544 | 161.874 | no |
| redo | 5 | 5 | 20 | 0 | 31.104 | 124.416 | 155.520 | 149.299 | 193.761 | 168.092 | no |
| redo | 10 | 10 | 15 | 0 | 62.208 | 93.312 | 155.520 | 149.299 | 193.761 | 168.092 | no |
| redo | 15 | 15 | 10 | 0 | 93.312 | 62.208 | 155.520 | 149.299 | 193.761 | 168.092 | no |
| redo | 20 | 20 | 5 | 0 | 124.416 | 31.104 | 155.520 | 149.299 | 193.761 | 168.092 | no |
| redo | 25 | 25 | 0 | 0 | 155.520 | 0.000 | 155.520 | 149.299 | 193.761 | 168.092 | no |
| branch_undo | 1 | 24 | 1 | 0 | 149.299 | 6.221 | 155.520 | 149.299 | 193.761 | 168.092 | no |
| branch_edit | 1 | 25 | 0 | 0 | 155.520 | 0.000 | 155.520 | 149.299 | 193.761 | 168.092 | no |

## Source audit / interpretation

- Ten transformation handlers plus undo/redo are mirrored from miniproj.cpp; inversion has no matching GUI button. Load/save/metadata and Qt preview are excluded.
- The original browse handler pushes the base image but does not initialize preprocessedImage. The first edit therefore pushes an empty snapshot; undo can restore an empty image. The memory trace intentionally retains this bug.
- Most operations use the base image, not the preceding result; filters are not fully composable. The horizontal and vertical flip share one flag; flags are not stored in history. No history cap exists. HSV hue uses the original saturating addition rather than circular wrap.
- These are sandbox CPU measurements, not end-to-end GUI latency or results on the original Windows laptop. High percentiles and FPS are workload/environment specific.
