# Lysview 2.1.7 · 계기판 지도 높이 보정 및 실차 확인

**Full height는 원래 배율을 유지합니다. 차량이 하단을 덮는 경우 검은 띠가 남을 수 있습니다.** PC에서 앱의 출력 경로와 설치를 시험했습니다. 실제 계기판에서 440행 전체가 보이는지는 차량에서 확인해야 합니다.

2.1.6도 표준 640×480 지도 버퍼의 40~479행을 채웠습니다. 하지만 출력 위치가 아래로 밀리면 마지막 행이 화면 밖으로 나갈 수 있었습니다. 2.1.7은 440행이 들어갈 공간이 있을 때 필요한 만큼만 위 여백을 줄입니다. 예를 들어 480행 화면에서 지도 레이어가 16행 아래에 있으면 레이어 내 24~463행에 그립니다. 화면 기준으로는 40~479행입니다. 공간이 부족하면 기존 배치를 유지합니다. 계기판 자체의 표시 영역과 순정 경고 표시는 변경하지 않습니다.

## 주차 중 440행 확인

1. 아래 방법으로 **Settings → Wheel → iPhone's map**과 **Full height**를 켭니다. **Map and turn** 또는 **Map**에서 440행을 출력할 수 있는 영상이 들어오고 지도 레이어를 확인하면 **Test 440**이 나타납니다.
2. **Test 440**을 누르면 10초 동안 지도 첫 행에 주황색 선, 384번째 행에 하늘색 선, 440번째 행에 초록색 선이 표시됩니다. 하늘색과 초록색 사이의 흰 눈금은 8행 간격입니다. **Stop test**를 누르거나 Wheel 화면을 나가면 조기에 끝납니다.
3. 계기판에 보이는 선과 Wheel 하단의 결과를 대조하세요. 예를 들어 **Plane 480 | Out 480 | Y 0 | Map 40-479**는 레이어 높이, 출력 높이, 레이어 시작 위치, 레이어에 그린 행 범위입니다. 행 범위는 0부터 셉니다. **384 + 440 in buffer**는 앱이 두 선의 가운데 픽셀을 출력 버퍼에서 다시 읽었다는 뜻입니다.

| 계기판에서 보이는 것 | 해석 |
|---|---|
| 위쪽 주황색과 아래쪽 초록색 선이 모두 보임 | 지도 양 끝까지 보입니다. 눈금이 사라진 뒤에도 검은 부분이 있으면 영상 자체의 여백을 확인하세요. |
| 하늘색까지만 보이고 버퍼에는 두 선이 있음 | 앱이 하단까지 썼지만 출력 범위 또는 계기판의 가림 때문에 하단이 보이지 않을 수 있습니다. |
| 버퍼에서 440을 확인하지 못함 | 레이어 높이와 복사 결과를 확인해야 합니다. 계기판의 가림으로 단정할 수 없습니다. |

검사 결과는 화면에만 표시합니다. 사진이나 차량 데이터를 저장하거나 전송하지 않습니다.

## Map and turn에서 방향 안내를 위에 표시하려면

1. 주차한 상태에서 계기판에 차량 지도를 띄운 뒤 **Wheel map** 또는 **Settings → Wheel**에서 **iPhone's map**을 켭니다.
2. **It shows → Map and turn**, **Map view → More ahead**, **Full height → 켬**을 선택합니다. **Ahead**와 **Full height 끔**에서도 상단 정렬을 지원합니다.
3. 아이폰을 분리하고 Sensus가 완전히 다시 시작된 뒤 연결합니다. 앱만 다시 열면 이전 안내 영역이 남을 수 있습니다. 보기나 높이를 바꾼 뒤 **Restart Sensus to align turns at top**이 나타나면 같은 절차로 새 설정을 적용하세요.
4. **640 x 704 · crop 440 rows**가 표시되는지 확인합니다. 이 숫자는 영상에서 가져오는 행 수입니다. **Full height 끔**이면 384행입니다. 경로 안내를 시작해 방향 화살표와 거리가 지도 상단에 온전히 보이고 현위치 마커가 잘리지 않는지 확인하세요.

아이폰은 지도와 방향 안내를 한 영상에 그립니다. 2.1.6은 2.1.5의 지도 배율과 표시 시작 행을 유지하고, 방향 안내 영역이 각 보기의 지도 상단에서 16행 아래에 시작하도록 요청합니다. 아이폰에 전달하는 영역의 마지막 행은 519로 유지합니다.

| Map view | Full height | 2.1.5 안내 영역 위 여백 | 2.1.6 안내 영역 위 여백 |
|---|---:|---:|---:|
| Ahead | 끔 | 32행 | 16행 |
| More ahead | 끔 | 56행 | 16행 |
| Ahead | 켬 | 74행 | 16행 |
| More ahead | 켬 | 96행 | 16행 |

- 표는 선택한 설정으로 704줄 영상을 새로 요청했을 때의 값입니다. 실제 카드 안쪽 여백과 마커 위치는 아이폰과 내비게이션 앱에 따라 달라집니다. 2.1.6은 PC에서 검증했으며 실차 확인이 필요합니다.
- 이전 영상이 남아 있으면 카드가 잘리지 않는 범위까지만 지도 표시 위치가 바뀝니다. 호환되지 않는 이전 안내 영역은 Sensus 재시작 후 적용됩니다.
- **Original**로 전환한 뒤 Sensus가 다시 시작되면 기본 384줄 영상을 요청합니다. **Full height**를 켠 경우에는 448줄에서 중앙 440줄을 표시합니다.
- **Next turn**, 중앙 CarPlay 화면과 Android Auto의 동작은 그대로입니다. 마커나 카드가 잘리면 **Original**과 **Full height 끔**을 선택하고 재시작 안내를 따르세요.

## CarPlay FPS

[Zephyre195의 Lysview](https://github.com/Zephyre195/lysviewv2.0/tree/517243def330949964a091ffeaaa52421f356426)에
[CarPlay Full 0.1.9](https://github.com/Shrimpwoo/Volvo_Sensus_Carplay_Fullscreen_60fps/tree/9ccaf79ad01bd5b623ad04ea0c67f214fba4941f)의 녹색 FPS 표시를 적용했습니다.
CarPlay 영상 우측 상단에 약 1초마다 새 프레임 수를 표시합니다. 첫 측정 중에는 `--`가 보입니다.
새 영상이 없으면 연결 중에도 `0`이 표시될 수 있습니다. FPS 표시 위를 터치해도 CarPlay로 전달됩니다.

## Sensus Homebrew에서 설치

순정 CarPlay가 활성화된 **IHU 3.2**용 비공식 시험판입니다. 실차 검증 전이며 헤드유닛 손상 위험이 있습니다.
주차한 상태에서 진행하세요. **두 앱 중 하나만 설치**하고 기존 CarPlay Full과 동시에 실행하지 마세요.

1. **Repositories → Add repository**에서 `Shrimpwoo/lysviewv2.1`을 추가하고 **Refresh**를 누릅니다. Discover 목록에는 표시되지 않습니다.
2. **Apps**에서 대시보드와 Android Auto가 필요하면 **Lysview**, CarPlay만 쓰려면 **Lysview CarPlay**를 선택합니다.
3. 처음이라면 **Install**을 누릅니다. 이 저장소의 이전 Lysview를 쓰고 있다면 **Installed → Lysview → Update**를 누릅니다. 지도 높이 보정과 **Test 440**은 **Lysview 2.1.7**에서 지원하며, 전용 앱 **Lysview CarPlay**는 **2.1.0**을 유지합니다. 원본을 Homebrew로 이미 설치했다면 앱의 **From …** 버튼에서 **Shrimpwoo/lysviewv2.1**을 선택하고 출처 변경을 확인합니다.
   USB로 설치한 앱은 Homebrew에서 덮어쓸 수 없습니다. QwenPlay는 Lysview와 앱 ID가 같으므로 교체하지 마세요.
4. 앱을 열고 아이폰을 연결합니다. 대시보드에서는 **CarPlay**를 누릅니다. 처음에 영상이 작게 나오면 아이폰을 분리했다가 다시 연결하세요.

**이전 버전 복원**은 **Installed → 앱 선택 → Versions**에서 가능합니다. Lysview 2.1.6부터 2.1.0까지의 버전과 원본 Lysview 2.0.2 및 Lysview CarPlay 1.0.0을 보존했습니다. 복원 후에도 Sensus를 완전히 재시작하세요.

## What changed in 2.1.7

**Full height** preserves the native scale. When the 640-wide map plane starts below the top of the active output, Lysview now reduces the upper margin just enough to fit 440 rows if possible. The standard 480-row layout at Y = 0 still uses rows 40–479. If fewer than 440 rows are available, the previous framing is retained. **The cluster can still hide the bottom of the map. On-car verification is pending.**

While parked, use **Settings → Wheel → Test 440** with a live full-height map. The first row is marked in amber, row 384 in cyan and row 440 in green, with white ticks every eight rows between them. The marks disappear after ten seconds. The buffer result checks the centre pixel of each lower line after copying. Compare it with the lines you can actually see on the cluster.

## What changed in 2.1.6

In **Map and turn**, the phone now receives a guidance area starting 16 rows below the top of each forward view. With **More ahead** and **Full height** on, the requested top moves up by 80 rows. The map still starts at row 112 of the 704-row stream, at the same scale. The phone controls the final placement of the banner and marker.

Select the view and height while parked. Disconnect the iPhone, let Sensus restart fully and reconnect the phone. Repeat when **Restart Sensus to align turns at top** appears. Until the display restarts, the app limits cropping to protect the existing turn card. PC tests cover the framing and Homebrew upgrade and rollback. On-car verification is pending.

## What changed in 2.1.0

Both apps show a green 48 × 48 FPS badge at the top right of the active CarPlay picture, including the centred 748 × 480 view.
The count measures new CarPlay frames followed by Qt's `frameSwapped()` signal. Repainting the same frame does not increase it.
It does not measure panel refresh rate or change the phone's frame rate. The badge disappears outside CarPlay.

The two packages retain their original app IDs. The Homebrew index is [spappstore.json](spappstore.json).
The Windows CE builds, offscreen Qt pages and Homebrew 1.2.0 installation paths have been checked on a PC. This release still needs testing on a head unit.

## Lysview features

> [!NOTE]
> The code in this repository was mostly generated by AI.

A dashboard for Volvo SPA Sensus head units that opens **CarPlay** and **Android Auto in full view**: 748 × 856 pixels
instead of the car's own 748 × 480, with nothing but the head unit itself. No adapter, no second computer.

It has:

* **CarPlay**, with up to 60 pictures a second
* **Android Auto** by cable, from aaayd's Android Auto+
* **The driver display (work in progress)**: the phone's map behind the wheel, or the miles to empty and the fuel use
* **The car**: doors, tailgate, windows, tyres, fuel and distance, with a message when a door is open or a tyre is low
* **The weather** and **the cheapest fuel** near the car (Great Britain)
* **News**, **Wikipedia** and a **Browser**, and **Lights off**, a small puzzle
* a light and a dark look that follow the car, and five button colours

> [!CAUTION]
> **Installing unofficial software can permanently damage your car's head unit.** This software is provided as is, with no
> warranty. You use it entirely at your own risk, and the authors accept no responsibility for any damage.

> [!WARNING]
> **The driver display is work in progress.** It can stutter, freeze or stop CarPlay, and the head unit may restart. It is off until you turn it on. If anything goes
> wrong, turn it off.

This is a personal project, updated for what its author wants to use. There is no promise of support, of fixes or of further versions.

> [!IMPORTANT]
> **This project is not affiliated with Volvo, Apple or Google in any way**, and **no Volvo VBF files or firmware are included or will be
> provided.** The VBF you build here contains only this app.

## What you need

* A Volvo with an **IHU 3.2** head unit, with CarPlay already enabled for an iPhone, or an Android phone with Android Auto. With any other CarPlay program than the one it was made
  for, Lysview changes nothing and says so.
  **The IHU 3.0 is not supported yet**: there Lysview leaves CarPlay, Android Auto and the driver display alone. For Android Auto on a 3.0, use aaayd's
  [Android Auto+](https://github.com/aaayd/SPAppstore-Repo).
* For a USB build only, a **FAT32** USB stick and a computer with Python 3.9 or newer and an internet connection.

## Install it with Homebrew

The easy way, if the car has [Homebrew](https://github.com/aaayd/SPAppstore), aaayd's app store for these head units:

1. Open **Repositories**, tap **Add repository**, enter `Shrimpwoo/lysviewv2.1` and refresh.
2. Open **Apps**, choose one of these and tap **Install**. If you already use the upstream repository, tap the **From …** button and select this repository to switch sources.

| App | |
|---|---|
| **Lysview** | all of the above |
| **[Lysview CarPlay](carplay/README.md)** | CarPlay in full view, and nothing else |

Install only one variant. Keep CarPlay Full closed when using Lysview. In **Installed → Versions** you can restore the original Lysview 2.0.2 or Lysview CarPlay 1.0.0.


* **If Lysview was installed from a USB stick**, Homebrew leaves it alone. Remove it from the car first, then install it in Homebrew.
* The app **QwenPlay** from another repository has the same app number as Lysview. A car can have only one of the two, and Homebrew may offer one as an update of the other: do not take it.

The rest of this page builds a file for a USB stick instead, for a car without Homebrew.

## 1. Build the file for the USB stick

Download this repository (**Code**, **Download ZIP**, then unpack it) or clone it. In its folder:

```sh
pip install ziglang pillow certifi
```

```sh
python build.py usb AA
```

This makes one file, `build/usb/Lysview_v2.1.6.vbf`.

`AA` are the version letters: two capital letters. The car skips a file whose letters it already has, so **use higher ones for
every new file** (`AB`, `AC`, ... `BA`). Other community apps installed from USB can use the same part number (31667039), so also
go higher than the letters you used for those.

## 2. Install it from the USB stick

1. Copy the `.vbf` file to the **root** of the USB stick, not into a folder. Remove any other `.vbf` files from the stick.
2. Plug the stick into the car.
3. The car offers a **Gracenote** update. That is this app: install it.
4. When it has finished installing, leave the USB stick in, lock the car and leave it for **4-5 minutes**.
5. Unlock the car and turn it back on. Check that **Lysview** is among your apps.
6. Once you see it there, you can take out the USB stick.

It takes the place of an earlier Lysview. **Do not have Phone View, CarPlay Full or Android Auto+ open beside it**: they use the same parts of the head unit.

If the car says *"a newer version is installed"*, build the file again with higher letters.

## Using it

### CarPlay

1. Open Lysview. It goes to full view by itself.
2. Tap **CarPlay**. If the iPhone was connected before Lysview started, CarPlay opens small. Unplug the iPhone and
   connect it again: then it has the full size.
3. To leave CarPlay, use the car's home button.

### Android Auto

1. Turn off auto-launch of the car's own Android Auto, in the car's settings.
2. Tap **Android** once. That turns it on, and it is remembered for the next start of the car.
3. Plug the phone in with a data cable, in the socket that the car's own Android Auto uses, and unlock it. Accept what it asks the first time.
4. Its picture opens by itself. To leave it, use the car's home button. Size, pictures per second and the map are in **Settings**, **Phones**, **Android Auto**.

It is by cable only so far, and shown in full view only.

### Behind the wheel (work in progress)

**Expect it to stutter, freeze or stop CarPlay.** Everything here is off until you turn it on. If it goes wrong, turn it off again, or restart the head unit.

Show the car's own map behind the wheel first. What you turn on takes its place, and the car's own map comes back when you turn it off.

* **An iPhone's map**: tap **Wheel map**, turn on **iPhone's map**, then unplug the iPhone and connect it again. It is a map of its own and stays while Spotify or anything else is open in CarPlay.
  The head unit's processor decodes it, so that the video chip is left to CarPlay. If it stutters or the unit gets slow, choose **Decoded by**, **Video chip**, and connect the iPhone again.
* **An Android phone's map**: **Settings**, **Phones**, **Android Auto**, **Map behind the wheel**.
* **Miles and mpg** are there while no phone's map is. Tap **Wheel map**, **Miles and mpg**.

### Your own dashboard

Tap the settings at the top right. **Look** has light or dark and five button colours. **Home** chooses which shortcuts are in the bar, in which order, and whether weather and fuel prices are there.

### The car

Tap the tile with the miles. Lysview does not know what your car says when everything is shut. So shut everything once, check the tyres, and tap **Set as all shut**. It is no
replacement for the car's own warnings.

### Weather and fuel prices

Tap **Weather** or **Fuel** above the car and choose your town once. If the car tells where it is, both follow the car from then on; else they stay with the town. The weather service, Open-Meteo, gets the
place rounded to about 10 km, and the town's name when you look for it. The prices are the lists that some British retailers publish (Asda, Esso, SGN and others). Which stations are near is worked out in the car, so no
retailer learns where you are. Nothing is asked before you choose a town or while CarPlay is on the screen.

### A picture of your own car

Take a picture of a car from the front, without its surroundings, 640 × 450 or in that ratio, that you may use:

```sh
python art/car.py my-car.png Lysview
```

Put the folder `Lysview` that this makes onto a USB stick, and the stick into the car while Lysview is open and CarPlay is not.

### Good to know

* **Use CarPlay only in Lysview while Lysview runs.** The car's own CarPlay view can stay black meanwhile.
* The larger size is only in the head unit's memory. No file or setting of the car is changed, and a restart of the head unit
  without Lysview brings back the car's own size.
* If the head unit goes down within a minute of Lysview's start, the next start leaves the size alone. A tap on the CarPlay tile
  sets it again.
* The reversing camera, calls and messages of the car come first. Full view and CarPlay come back after them by themselves.
* The car starts the app that was open last, about a minute after it is switched on. Lysview then goes to full view, and opens CarPlay if it was open when the car was left. The car may refuse this.
* The browser uses the web engine that is in the car already, from 2013. Simple pages work best, and it plays no video. It gets no
  security updates: **do not log in, bank or pay with it.** It keeps no cookies and no history.
* Lysview keeps no log.
* You are responsible for driving safely and for the law where you drive.

## How it works

The car's own program `DiPO.exe` talks to the iPhone, and still does. Lysview ([view/carplay.c](view/carplay.c)) writes a larger
picture size into that program's memory, tells it that CarPlay is on the screen, reads the H.264 stream along with the car's own
player, and shows it through a decoder of its own. Before it writes anything, it compares the running program with the one it was
made for by a checksum. The iPhone's map comes from the same program: a small piece of code in its memory asks the iPhone for the second picture that CarPlay has for a car's
instrument cluster ([view/inside.c](view/inside.c)). All of it is in memory, and a restart of the head unit removes it. The browser ([web/main.cpp](web/main.cpp)) is a program of its own, so a page that ends it does not end
CarPlay. So is Android Auto ([auto/](auto/README.md)).

## Checking the FPS display on a PC

After installing the build dependencies, run the following from the project root. PySide6 is used only for the desktop UI checks.

```sh
python build.py
python build.py carplay
python -m pip install PySide6
python tests/test_fps_qml.py
python -m ziglang cc -O2 -fno-exceptions -fno-rtti tests/test_fps.cpp -o build/test_fps.exe
./build/test_fps.exe
```

The C++ test exits with zero on success. It covers fresh frames, missed and duplicate swaps, idle repaints, elapsed time, pauses and a wrapping clock.

## Licence

* The app is under the [GPL 2.0](LICENSE). See [NOTICE.txt](NOTICE.txt).
* The iPhone's map is decoded with FFmpeg's H.264 decoder (LGPL 2.1 or later), the same files as below, with what is in `h264/`.
* Android Auto, everything in `auto/`, is a program of its own under the [GPL 3.0](auto/LICENSE). It includes [BearSSL](auto/third_party/bearssl/LICENSE.txt) (MIT) and FFmpeg's
  H.264 decoder ([LGPL 2.1 or later](auto/third_party/ffmpeg/COPYING.LGPLv2.1)): see [auto/THIRD-PARTY.md](auto/THIRD-PARTY.md).
* The build tools in `ihu/` are by aaayd, from [SPAppstore](https://github.com/aaayd/SPAppstore), under the
  [PolyForm Noncommercial License 1.0.0](ihu/LICENSE.md): any noncommercial use is allowed, selling is not.
* `ihu/openihu/` is from the OpenIHU SDK, under the [MIT licence](ihu/openihu/LICENSE).
* `web/stb/` is in the public domain. The list of certificate authorities in the package is Mozilla's, under the
  [MPL 2.0](https://mozilla.org/MPL/2.0/).

## Credits

**Thank you** for your work and for sharing it:

* **aaayd** ([SPAppstore](https://github.com/aaayd/SPAppstore), SensusAuto and SensusMirror), and everybody who worked on
  **[Android Auto+](https://github.com/aaayd/SPAppstore-Repo)**, among them **Joker** and **AYastrebov**, who brought its map behind the wheel
* **nis057489** ([CarPlay Core](https://github.com/nis057489/Sensus-CarPlay-Core)): 60 pictures a second, drawn as they arrive
* **mrmees** ([OpenAuto Prodigy](https://github.com/mrmees/openauto-prodigy) and [open-android-auto](https://github.com/mrmees/open-android-auto)) and **opencardev**
  ([aasdk](https://github.com/opencardev/aasdk)), on whose work Android Auto+ is built
* **carl0sra1n** ([CivicAltScreen](https://github.com/carl0sra1n/CivicAltScreen)), **mossyhub** ([openautolink](https://github.com/mossyhub/openautolink)) and **luka-dev**
  ([mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi)), who showed how an iPhone sends its map to a car
* **Thomas Pornin** ([BearSSL](https://bearssl.org)) and the [FFmpeg](https://ffmpeg.org) developers
* [OpenIHU](https://github.com/x119/OpenIHU)
* **[Open-Meteo](https://open-meteo.com)**, whose weather this is (CC BY 4.0)
* **Saki** ([sensus-capture](https://github.com/sls13n/sensus-capture))
* **madboydwg** ([vbf-usb-pack](https://github.com/madboydwg/vbf-usb-pack))
* **Sean Barrett** and others ([stb_image](https://github.com/nothings/stb)), and **Rasmus Andersson** ([Inter](https://rsms.me/inter/), the letters behind the wheel)

Lysview is an independent project. It is not part of, affiliated with or endorsed by any of them, Volvo Cars, Apple or Google. "Android Auto" is a trademark of Google, "CarPlay" one of Apple.
