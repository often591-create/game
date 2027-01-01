# Third-party code and data

## Characters on the shop signs

`Preview/SignGlyphs.h` holds small pictures of 44 characters drawn from Noto Sans
CJK SC Bold, (c) 2014-2021 Adobe, SIL Open Font License 1.1,
https://openfontlicense.org .

## Map of Chongqing

`Preview/assets/yuzhong.bin`, `yuzhong-map.bin` and `yuzhong-rail.bin` are made by
`Tests/Tools/real_city.py` and `Tests/Tools/real_rail.py` from the sources below.
The cities in the branch `maps` (`taipei.zip`, `taipei2.zip`, `tokyo.zip`, `seoul.zip`) are made the same way:

- Overture Maps Foundation, release 2026-12-16.0: transportation, buildings and
  base themes. (c) OpenStreetMap contributors, Overture Maps Foundation.
  Available under the Open Database License 1.0 (ODbL),
  https://opendatacommons.org/licenses/odbl/1-0/ . Some buildings come from
  other sources listed at https://docs.overturemaps.org/attribution/ .
- Copernicus DEM GLO-30. (c) DLR e.V. 2010-2014 and (c) Airbus Defence and Space
  GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA; all
  rights reserved.

The three files are a derivative database and are offered under the ODbL 1.0 as
well. Road heights, unknown building heights and facades are estimates and do
not come from the sources.

## Snapdragon Game Super Resolution 1

Used in `Preview/post.frag` (ported from `sgsr1_shader_mobile`).
https://github.com/SnapdragonStudios/snapdragon-gsr

Copyright (c) 2025, Qualcomm Innovation Center, Inc. All rights reserved.

```
Copyright (c) 2023, Qualcomm Innovation Center, Inc. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.

SPDX-License-Identifier: BSD-3-Clause
```

## Water recordings

`Preview/assets/rainfall.wav`, `wetroad.wav` and `splash0.wav` to `splash3.wav`
and `thunder0.wav`, `thunder1.wav` were cut, filtered, layered and looped for this game from recordings collected by
[Blanket](https://github.com/rafaelmardojai/blanket/blob/master/SOUNDS_LICENSING.md)
(edited there by Porrumentzio where noted). `Tests/Tools/water_sounds.py` shows how.

| Recording | Author | License |
| --- | --- | --- |
| [Rain](https://freesound.org/people/alex36917/sounds/524605/) (edited) | alex36917 | [CC BY](https://creativecommons.org/licenses/by/4.0/) |
| [Waves](https://freesound.org/people/Luftrum/sounds/48412/) (edited) | Luftrum | [CC BY](https://creativecommons.org/licenses/by/4.0/) |
| [Boat](https://freesound.org/people/Falcet/sounds/439365/) (edited) | Falcet | CC0 |
| [Storm](https://freesound.org/people/digifishmusic/sounds/41739/) (edited) | Digifish music | [CC BY](https://creativecommons.org/licenses/by/4.0/) |
| [Stream](https://freesound.org/people/gluckose/sounds/333987/) | gluckose | CC0 |

`jetroar.wav` and `jetwhine.wav` are not recordings; `Tests/Tools/jet_sounds.py` makes them.

## National map

- `Preview/src/Outline.java`: [Natural Earth](https://www.naturalearthdata.com/) 1:50m land, simplified. Public domain.
- Coordinates in `Preview/src/Gazetteer.java` were checked against [GeoNames](https://www.geonames.org/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
