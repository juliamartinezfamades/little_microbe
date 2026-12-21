# Little Microbe

An interactive Petri dish controlled with hand gestures. Three species of microbes move, hunt, merge, reproduce and mutate, and the visitor changes the conditions of the ecosystem with one hand in front of a webcam.

## Credits

Hand detection is based on **HandTracker** by **ZKM | Hertz-Lab** (Dan Wilcox), Copyright (c) 2021 ZKM | Karlsruhe, BSD Simplified License (see `LICENSE.txt`). Developed within the project "The Intelligent Museum".

- Addon: [ofxTensorFlow2](https://github.com/zkmkarlsruhe/ofxTensorFlow2) (ZKM | Hertz-Lab)
- Model: Google MediaPipe Hand Tracking, converted to TensorFlow 2 from [depthai_hand_tracker](https://github.com/geaxgx/depthai_hand_tracker) by geaxgx

We took from HandTracker the model loading and image preprocessing. The ecosystem, the gesture recognition, the graphics and the sound were built for this project.

## Controls

| Hand gesture | Effect |
|---|---|
| Fist | Attract the colonies |
| Open hand | Disperse and break them |
| V (index + middle) | Reproduce with mutations |
| L (thumb + index) | Grab and move a colony |

| Key | Effect |
|---|---|
| 1 / 2 / 3 | Reproduce / attract / disperse |
| Mouse drag | Move a colony |
| r / m / h / s | Restart / mute / hide information / screenshot |
| c | Hand calibration (writes `bin/data/hand-calibration.csv`) |

## Build

1. Install [openFrameworks](https://openframeworks.cc/download/) 0.12.1.
2. Install ofxTensorFlow2 in `openFrameworks/addons` and the TensorFlow C library in its `libs/tensorflow` folder, following the addon README.
3. Download the model so that it is in `bin/data/model` (`scripts/download_model.sh`, needs a Unix shell, curl and unzip).
4. Create or update the project with the OF Project Generator.
5. On Windows the addon does not configure TensorFlow automatically: add its `include` folders (`libs/tensorflow/include`, `libs/cppflow/include`), link `tensorflow.lib` and copy `tensorflow.dll` into `bin`.

## Files (`src/`)

- `main.cpp`: entry point
- `ofApp.h/.cpp`: main loop and drawing
- `Ecosystem.h`: simulation rules
- `Colony.h`: data of a colony
- `Colors.h`: species colours
- `ColonyShader.h`: blob shader
- `HandControl.h`: camera, model and gestures
- `Sound.h`: real-time sound synthesis

## Use of generative AI

We used Claude (Anthropic) to help us set up the project, build its basic structure and work on different functions, mostly the parts involving mathematical calculations. The creative decisions are ours. We have reviewed all the code and we understand everything we are submitting.

## Links

- Video: https://youtu.be/IiYbuU98a-s
- GitHub: https://github.com/juliamartinezfamades/little_microbe
