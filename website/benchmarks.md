# Benchmarks

Stock React Native (Fabric) against Loom on two older phones, a low-end Android phone and an iPhone XS Max, in the same
benchmark app: cold launch into every screen, a real-photo feed, opening screens, scrolling long lists, text updates
through `useState`, animation and memory. Numbers are medians, with the lowest and highest run in brackets.

## What was measured

- **Devices.** Infinix X6516 (Unisoc SC9863A, 2 GB RAM, Android 12 Go), 32-bit build (`armeabi-v7a`), and an iPhone XS
  Max (A12, 2018, 60 Hz).
- **Builds.** Release builds from the main branch. Android apps are installed the way a store installs them: baseline
  profile, then `speed-profile` ahead-of-time compilation. The runner checks this before every run and stops when a
  build is not compiled that way. Both builds run the same app code and the same libraries. Where a list is compared
  across builds, Legend List runs on both; LoomList is measured as its own row.
- **Loom configuration.** JavaScript on a background thread, the Loom JS renderer and view folding. First-screen
  snapshots are off, so launch numbers are plain cold launches.
- **The launch measure.** Time from the start of a cold launch to the first committed frame of the screen,
  taken from native marks. Every launch is a fresh process.
- **Order.** Every screen is launched once uncounted to fill its caches, then 3 times (5 for the feed). On Android the
  two builds alternate launch by launch, so heat does not favour one build. On the iPhone they alternate round by round:
  each round installs one build over the other and launches it once uncounted. The network profile was the same for both.
- **A clear difference.** One build counts as faster only when the ranges of the two builds do not overlap.
- **Raw results.** The files `infinix-x6516-*-2026-12-24.jsonl` and `iphone-xs-max-*-2026-12-24.jsonl`, produced by
  `apps/loom-bench-app/bench/run.js` (see its README). Anyone with the same phones can rerun them.

## Cold launch

On the Infinix the average median across the 20 screens is **1763 ms with Loom against 2686 ms on stock**: Loom is 34% faster on average, and clearly faster on 20 of 20 screens.

### Infinix X6516

| Screen | Stock | Loom | Difference |
| --- | --- | --- | --- |
| settings | 3034 ms (2988-3097) | 1633 ms (1605-1661) | 46% faster |
| calendar | 2610 ms (2599-2620) | 1467 ms (1450-1482) | 44% faster |
| editor | 2549 ms (2548-2574) | 1556 ms (1551-1566) | 39% faster |
| shop | 2947 ms (2838-2947) | 1800 ms (1791-1896) | 39% faster |
| feed-detail | 2522 ms (2514-2568) | 1571 ms (1569-1602) | 38% faster |
| sheets | 2257 ms (2233-2320) | 1410 ms (1398-1416) | 38% faster |
| home | 2486 ms (2464-2488) | 1577 ms (1558-1627) | 37% faster |
| stress-mount | 2120 ms (2076-2129) | 1348 ms (1339-1364) | 36% faster |
| media | 2818 ms (2818-2848) | 1813 ms (1780-1834) | 36% faster |
| search | 2385 ms (2357-2419) | 1536 ms (1523-1536) | 36% faster |
| product | 2512 ms (2512-2554) | 1623 ms (1614-1641) | 35% faster |
| reader | 3405 ms (3400-3458) | 2259 ms (2206-2268) | 34% faster |
| chats | 2654 ms (2620-2664) | 1783 ms (1756-1788) | 33% faster |
| onboarding | 2370 ms (2368-2418) | 1605 ms (1602-1627) | 32% faster |
| chat-thread | 2328 ms (2318-2330) | 1591 ms (1580-1611) | 32% faster |
| notes | 2759 ms (2735-2804) | 1914 ms (1873-1922) | 31% faster |
| profile | 3042 ms (3019-3056) | 2128 ms (2082-2249) | 30% faster |
| dashboard | 2388 ms (2326-3199) | 1682 ms (1616-1714) | 30% faster |
| home-legend | 2294 ms (2225-2332) | 1616 ms (1596-1629) | 30% faster |
| map | 4247 ms (4176-4530) | 3351 ms (3314-3473) | 21% faster |

### iPhone XS Max

The iPhone launches these screens in about a third of a second on both builds, and the difference is smaller: **340 ms with Loom against 365 ms on stock** on average. Loom is clearly faster on 14 of 20 screens, stock on 1 (`reader`), and on the other 5 the ranges overlap. `notes` varies most from launch to launch on both builds; without it the averages are 337 ms and 345 ms.

| Screen | Stock | Loom | Difference |
| --- | --- | --- | --- |
| notes | 735 ms (445-802) | 410 ms (371-610) | ranges overlap |
| shop | 346 ms (339-352) | 274 ms (264-308) | 21% faster |
| feed-detail | 344 ms (341-349) | 276 ms (269-282) | 20% faster |
| dashboard | 336 ms (314-337) | 281 ms (249-294) | 17% faster |
| chat-thread | 292 ms (284-303) | 248 ms (247-249) | 15% faster |
| chats | 350 ms (332-367) | 301 ms (294-305) | 14% faster |
| settings | 628 ms (613-635) | 551 ms (545-558) | 12% faster |
| sheets | 259 ms (246-264) | 228 ms (223-236) | 12% faster |
| calendar | 302 ms (298-304) | 269 ms (265-275) | 11% faster |
| home | 289 ms (284-300) | 262 ms (260-265) | 9% faster |
| product | 273 ms (271-275) | 249 ms (246-251) | 9% faster |
| home-legend | 297 ms (294-303) | 271 ms (266-278) | 9% faster |
| editor | 277 ms (276-278) | 255 ms (244-258) | 8% faster |
| onboarding | 271 ms (265-274) | 251 ms (246-256) | 7% faster |
| search | 299 ms (298-300) | 280 ms (278-283) | 6% faster |
| map | 356 ms (354-359) | 350 ms (323-368) | ranges overlap |
| media | 283 ms (275-285) | 282 ms (276-282) | ranges overlap |
| stress-mount | 235 ms (232-242) | 265 ms (237-267) | ranges overlap |
| reader | 717 ms (589-724) | 941 ms (839-956) | 31% slower |
| profile | 407 ms (393-423) | 560 ms (405-564) | ranges overlap |

`reader` renders a long document whose texts are all replaced after the first layout. Loom has the first version on screen sooner and then draws the second one as well.

## Feed with real photos

A social feed with real photos and avatars (Legend List on both builds, 600 posts restored from the app's local cache). Cold launch to the first committed frame, 5 launches per build.

| Phone | Stock | Loom | Loom is faster by |
| --- | --- | --- | --- |
| Infinix X6516 | 2282 ms (2220-2294) | 1577 ms (1561-1617) | 31% |
| iPhone XS Max | 279 ms (268-295) | 252 ms (242-272) | ranges overlap |

## Opening a screen

From the home screen, the app opens each of the other screens in turn and goes back. The time runs from the start of the navigation to the first committed frame that has the screen's content. 3 runs per build; the numbers are the average of the medians.

| Phone | Stock | Loom | Loom is faster by | Clearly faster with Loom |
| --- | --- | --- | --- | --- |
| Infinix X6516 | 1554 ms | 1030 ms | 34% | 17 of 19 screens |
| iPhone XS Max | 307 ms | 193 ms | 37% | 19 of 19 screens |

## Scrolling

Long, image-heavy lists on three setups: Legend List on stock React Native, Legend List on Loom, and LoomList on Loom. CPU per frame is the CPU time of every thread of the app divided by the frames drawn. The blank area is how much of the list was empty, on average over the frames. 3 runs per setup.

### Infinix X6516

A normal fling is the runner's default swipe; fast flings are a quick swipe over 70% of the screen, repeated 14 times. The range is in brackets.

| List | Step | Build | Frames per second | CPU per frame | Frames over 32 ms | Average blank area |
| --- | --- | --- | --- | --- | --- | --- |
| Feed | Normal fling | Legend List, stock | 57 | 28 ms | 24 (4-24) | 0% |
| Feed | Normal fling | Legend List, Loom | 57 | 26 ms | 1 (1-1) | 0% |
| Feed | Normal fling | LoomList, Loom | 56 | 18 ms | 1 (1-1) | 0% |
| Feed | Fast flings | Legend List, stock | 55 | 33 ms | 227 (190-260) | 58% |
| Feed | Fast flings | Legend List, Loom | 56 | 30 ms | 110 (61-303) | 25% |
| Feed | Fast flings | LoomList, Loom | 55 | 20 ms | 0 (0-18) | 0% |
| Chat | Normal fling | Legend List, stock | 58 | 30 ms | 1 (1-1) | 6% |
| Chat | Normal fling | Legend List, Loom | 57 | 29 ms | 1 (1-1) | 6% |
| Chat | Normal fling | LoomList, Loom | 56 | 19 ms | 1 (1-1) | 0% |
| Chat | Fast flings | Legend List, stock | 55 | 32 ms | 168 (88-264) | 62% |
| Chat | Fast flings | Legend List, Loom | 59 | 29 ms | 118 (0-225) | 64% |
| Chat | Fast flings | LoomList, Loom | 55 | 22 ms | 0 (0-1) | 0% |

Scrolling is capped at the display's refresh rate, so the frame rate is about the same for all three. The differences are in CPU per frame, in frames that took longer than 32 ms, and in blank rows: LoomList left no blank area in any step, while Legend List left 58% of the feed blank during fast flings on stock and 25% on Loom. In the chat, Legend List leaves a large share blank during fast flings on both builds.

### iPhone XS Max

A scripted scroll moves the list at the same speeds on every setup for 6 s, without touches.

| List | Build | Frames per second | CPU per frame | Main thread per frame | Average blank area |
| --- | --- | --- | --- | --- | --- |
| Feed | Legend List, stock | 60 | 9.0 ms | 5.4 ms | 0% |
| Feed | Legend List, Loom | 60 | 7.2 ms | 3.5 ms | 0% |
| Feed | LoomList, Loom | 60 | 4.8 ms | 3.2 ms | 0% |
| Chat | Legend List, stock | 60 | 9.1 ms | 4.8 ms | 7% |
| Chat | Legend List, Loom | 60 | 7.2 ms | 3.1 ms | 7% |
| Chat | LoomList, Loom | 60 | 6.5 ms | 4.3 ms | 0% |

All three hold 60 frames per second. Legend List needs 21% less CPU per frame on Loom than on stock in the feed, and LoomList 47% less.

## Text updates with useState

A screen of about 1,200 absolutely positioned text cells. Every frame, 240 of them are rewritten through each cell's own `useState`, in a 6 s window after warm-up, 5 runs per build. It is plain React Native code and runs unchanged on both builds. This is a stress test, and neither build reaches 60 frames a second on these phones.

### Infinix X6516

| Build | Frames drawn in the window | Frames per second | JavaScript thread busy | Main thread per frame |
| --- | --- | --- | --- | --- |
| Stock | 29 (28-30) | 4.8 | 6.0 s | 58 ms |
| Loom | 73 (70-74) | 12.2 | 5.7 s | 61 ms |

Loom draws 2.5× as many frames, with no overlap between the ranges.

### iPhone XS Max

| Build | Frames drawn in the window | Frames per second | JavaScript thread busy | Main thread per frame |
| --- | --- | --- | --- | --- |
| Stock | 72 (70-74) | 12.0 | 5.6 s | 82 ms |
| Loom | 70 (68-72) | 11.7 | 2.4 s | 82 ms |

Here the main thread, which draws the text, is the limit on both builds, and they show the same number of updates. Loom leaves the JavaScript thread free for more than half of the window.

## Animation

300 small circles bouncing inside a box, each with its own animated style, once with Reanimated (a worklet per circle, driven by one frame callback) and once with React Native's own `Animated` and the native driver. The screen draws nothing else: the frame rate and CPU are read from outside by the bench's native probe over a 10 s window, after 3 s of warm-up. 3 runs per build; the range is in brackets. CPU per frame is the CPU time of every thread of the app divided by the frames drawn.

### Infinix X6516

| Library | Build | Frames per second | CPU per frame, all threads | Main thread per frame | JS thread per frame |
| --- | --- | --- | --- | --- | --- |
| Reanimated | Stock | 6.6 (6.6-6.6) | 193 (190-196) ms | 145 ms | 11.3 ms |
| Reanimated | Loom | 30.4 (30.2-30.5) | 48 (48-48) ms | 30 ms | 2.7 ms |
| Animated | Stock | 7.3 (7.0-7.6) | 249 (246-258) ms | 131 ms | 66.3 ms |
| Animated | Loom | 60.0 (59.3-60.0) | 26 (26-26) ms | 8 ms | 3.6 ms |

With Reanimated, Loom draws 4.6× the frames of stock on 75% less CPU per frame. With `Animated`, Loom draws 8.2× the frames on 90% less CPU per frame. Stock cannot keep up with 300 animated circles on this phone: both libraries stay near 7 frames a second.

### iPhone XS Max

| Library | Build | Frames per second | CPU per frame, all threads | Main thread per frame | JS thread per frame |
| --- | --- | --- | --- | --- | --- |
| Reanimated | Stock | 60.0 (60.0-60.0) | 7.4 (7.4-7.5) ms | 7.4 ms | 0.1 ms |
| Reanimated | Loom | 60.0 (60.0-60.0) | 6.8 (6.4-6.9) ms | 7.0 ms | 0.0 ms |
| Animated | Stock | 60.0 (60.0-60.0) | 7.6 (7.6-7.6) ms | 6.7 ms | 0.9 ms |
| Animated | Loom | 60.0 (60.0-60.0) | 7.4 (7.3-7.4) ms | 7.0 ms | 0.5 ms |

Both builds hold 60 frames per second, at about the same cost.

## Memory

Memory of the app with nothing mounted, then with 1,000 views and with 1,000 texts on screen, after a garbage collection. 3 runs per build; the range is in brackets.

### Infinix X6516

Native heap, where the renderer keeps its tree, layouts and text.

| Content | Stock | Loom | Difference |
| --- | --- | --- | --- |
| Before anything is mounted | 19.4 (19.4-19.4) MB | 14.1 (14.1-14.1) MB | 27% less |
| 1,000 views mounted | 38.6 (38.6-38.6) MB | 30.9 (30.9-30.9) MB | 20% less |
| 1,000 texts mounted | 35.2 (35.2-35.2) MB | 24.7 (24.7-24.7) MB | 30% less |

Across the 20 launch screens the whole app takes 130 MB with Loom against 137 MB on stock (PSS).

### iPhone XS Max

Memory footprint of the whole app, the number iOS limits an app by.

| Content | Stock | Loom | Difference |
| --- | --- | --- | --- |
| Before anything is mounted | 49.8 (49.8-49.9) MB | 41.3 (41.0-41.4) MB | 17% less |
| 1,000 views mounted | 57.8 (57.7-58.0) MB | 47.7 (47.4-47.7) MB | 17% less |
| 1,000 texts mounted | 84.6 (84.4-84.7) MB | 70.9 (70.8-71.2) MB | 16% less |

Across the 20 launch screens the average footprint is 77 MB with Loom against 90 MB on stock.

## Invalid launches

A launch that crashes, hangs or times out is recorded and left out of the medians, not hidden. None was
invalid in these runs.
