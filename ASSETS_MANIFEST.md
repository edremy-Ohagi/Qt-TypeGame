# Assets Manifest

Asset source root: `.Resources/`

The implementation should load resources through a central resource service and
package them with Qt `resources/typegame.qrc`. Do not hard-code absolute file
paths in code.

## Asset Policy

- Keep original file names unless there is a documented reason to rename.
- Use stable resource IDs in code, then map IDs to Qt resource aliases in one
  place.
- Register every bundled image and sound in `resources/typegame.qrc`.
- Runtime code should use qrc aliases such as `:/common/images/public_start.png`
  instead of paths under `.Resources/`.
- Missing images should show a safe placeholder or error UI without crashing.
- Missing sounds should disable that sound and log a warning.
- Large background music files should not block startup or the UI thread.
- Images must preserve aspect ratio or use intentional cropping/scaling.

## Common Images

| File | Intended Use |
| --- | --- |
| `.Resources/Common/Images/CANCEL.png` | Cancel button in settings |
| `.Resources/Common/Images/DEFAULT.png` | Default button in settings |
| `.Resources/Common/Images/MAIN_DLG_BG.png` | Common dialog background |
| `.Resources/Common/Images/MAIN_DLG_EXIT.png` | Dialog exit button |
| `.Resources/Common/Images/MAIN_DLG_REPLAY.png` | Dialog continue/replay button |
| `.Resources/Common/Images/NO.png` | No button |
| `.Resources/Common/Images/OK.png` | OK button |
| `.Resources/Common/Images/PUBLIC_END.png` | End button |
| `.Resources/Common/Images/PUBLIC_EXIT.png` | Exit button |
| `.Resources/Common/Images/PUBLIC_PAUSE.png` | Pause button |
| `.Resources/Common/Images/PUBLIC_SETUP.png` | Settings button |
| `.Resources/Common/Images/PUBLIC_START.png` | Start button |
| `.Resources/Common/Images/SLIDER_BG.png` | Slider track, tile if needed |
| `.Resources/Common/Images/SLIDER_SLIDER.png` | Slider handle |
| `.Resources/Common/Images/YES.png` | Yes button |

## Common Sounds

| File | Intended Use |
| --- | --- |
| `.Resources/Common/Sounds/ANIBTN_CLICK.wav` | Animated button click |
| `.Resources/Common/Sounds/ANIBTN_ENTER.wav` | Button hover |
| `.Resources/Common/Sounds/BTN_CLICK.wav` | Generic button click |
| `.Resources/Common/Sounds/GLIDE.wav` | Glide effect |
| `.Resources/Common/Sounds/TYPE.wav` | Typing effect where suitable |

## Apple Images

| File | Intended Use |
| --- | --- |
| `.Resources/Apple/Images/APPLE_BACKGROUND.png` | Apple game background |
| `.Resources/Apple/Images/APPLE_BAD.png` | Broken/missed apple |
| `.Resources/Apple/Images/APPLE_BASKET.png` | Basket decoration |
| `.Resources/Apple/Images/APPLE_DLG_BG.png` | Result dialog background |
| `.Resources/Apple/Images/APPLE_DLG_END.png` | End button in result dialog |
| `.Resources/Apple/Images/APPLE_DLG_NEXT.png` | Next-level button |
| `.Resources/Apple/Images/APPLE_DLG_REPLAY.png` | Replay/continue button |
| `.Resources/Apple/Images/APPLE_NORMAL.png` | Falling apple |
| `.Resources/Apple/Images/APPLE_SETUP.png` | Settings dialog background |
| `.Resources/Apple/Images/APPLE_SMALL.png` | Small apple in basket/stat UI |

## Apple Sounds

| File | Intended Use |
| --- | --- |
| `.Resources/Apple/Sounds/APPLE_BG.wav` | Apple background music |
| `.Resources/Apple/Sounds/APPLE_IN.wav` | Correct apple input |

## Space Images

| File | Intended Use |
| --- | --- |
| `.Resources/Space/Images/APPLE_SETUP.png` | Space settings background |
| `.Resources/Space/Images/CHECKBOX_BUTTON.png` | Reward mode checkbox |
| `.Resources/Space/Images/SPACE_BACKGROUND.png` | Space game background |
| `.Resources/Space/Images/SPACE_BOMB.png` | Bullet image |
| `.Resources/Space/Images/SPACE_CAPTION_BACK.png` | Letter label frame |
| `.Resources/Space/Images/SPACE_ENEMY_0.png` | Enemy aircraft |
| `.Resources/Space/Images/SPACE_ENEMY_4.png` | Meteor/enemy variant |
| `.Resources/Space/Images/SPACE_EXIT.png` | Space menu exit |
| `.Resources/Space/Images/SPACE_EXPLOSION_0.png` | Explosion animation source |
| `.Resources/Space/Images/SPACE_HISCORE_BG.png` | High-score background |
| `.Resources/Space/Images/SPACE_HISCORE.png` | High-score button |
| `.Resources/Space/Images/SPACE_LABEL_LIFE.png` | Life label |
| `.Resources/Space/Images/SPACE_LABEL_SCORE.png` | Score label |
| `.Resources/Space/Images/SPACE_LABEL_TIME.png` | Time label |
| `.Resources/Space/Images/SPACE_LIFE.png` | Empty life bar |
| `.Resources/Space/Images/SPACE_LIFE_OVER.png` | Life bar fill |
| `.Resources/Space/Images/SPACE_MAINMENU_BG.png` | Space main menu background |
| `.Resources/Space/Images/SPACE_OPTION.png` | Options button |
| `.Resources/Space/Images/SPACE_RETURN.png` | Return button |
| `.Resources/Space/Images/SPACE_SHIP.png` | Player ship |
| `.Resources/Space/Images/SPACE_STARS.png` | 1x5 star strip for starfield |
| `.Resources/Space/Images/SPACE_START.png` | Start button |

## Space Sounds

| File | Intended Use |
| --- | --- |
| `.Resources/Space/Sounds/SPACE_BG.wav` | Space background music |
| `.Resources/Space/Sounds/SPACE_BLAST.wav` | Enemy blast |
| `.Resources/Space/Sounds/SPACE_PLANEOUT.wav` | Enemy spawn |
| `.Resources/Space/Sounds/SPACE_SHOOT.wav` | Correct key / bullet shot |
| `.Resources/Space/Sounds/SPACE_WORDOUT.wav` | Reward word appears |
| `.Resources/Space/Sounds/UPGRADE.wav` | Difficulty upgrade |
