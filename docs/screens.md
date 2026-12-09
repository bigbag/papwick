# Screens

This page shows each screen of the firmware. `make screens` makes the pictures from the firmware code. See [Make the pictures](#make-the-pictures).

## Home screen and power

See [Platform](platform.md#home-screen).

| <img src="screens/home.png" width="200" alt="Home screen"> | <img src="screens/home-move.png" width="200" alt="Move an app"> | <img src="screens/power-off.png" width="200" alt="Power question"> |
| :-: | :-: | :-: |
| Home screen | Move an app | Power question |

## Settings

See [Platform](platform.md#settings).

| <img src="screens/settings-device.png" width="200" alt="Device"> | <img src="screens/settings-time.png" width="200" alt="Time"> | <img src="screens/settings-zone.png" width="200" alt="Time zone"> | <img src="screens/settings-set-time.png" width="200" alt="Set time"> |
| :-: | :-: | :-: | :-: |
| Device | Time | Time zone | Set time |

| <img src="screens/settings-wifi.png" width="200" alt="Wi-Fi"> | <img src="screens/settings-apps.png" width="200" alt="Apps"> | <img src="screens/settings-app.png" width="200" alt="Page of an app"> | <img src="screens/settings-about.png" width="200" alt="About"> |
| :-: | :-: | :-: | :-: |
| Wi-Fi | Apps | Page of an app | About |

| <img src="screens/settings-reset.png" width="200" alt="Reset all question"> |
| :-: |
| Reset all question |

## Workout

See [Apps](apps.md#workout).

| <img src="screens/workout-welcome.png" width="200" alt="Welcome"> | <img src="screens/workout-safety.png" width="200" alt="Safety"> | <img src="screens/workout-sex.png" width="200" alt="Sex"> | <img src="screens/workout-age.png" width="200" alt="Age"> |
| :-: | :-: | :-: | :-: |
| Welcome | Safety | Sex | Age |

| <img src="screens/workout-pushups.png" width="200" alt="Push-ups"> | <img src="screens/workout-result.png" width="200" alt="Plan result"> | <img src="screens/workout-home.png" width="200" alt="Home of the app"> | <img src="screens/workout-exercise.png" width="200" alt="Exercise"> |
| :-: | :-: | :-: | :-: |
| Push-ups | Plan result | Home of the app | Exercise |

| <img src="screens/workout-paused.png" width="200" alt="Paused workout"> | <img src="screens/workout-feedback.png" width="200" alt="How was it?"> | <img src="screens/workout-weight.png" width="200" alt="Weight log"> | <img src="screens/workout-stats.png" width="200" alt="Statistics"> |
| :-: | :-: | :-: | :-: |
| Paused workout | How was it? | Weight log | Statistics |

| <img src="screens/workout-settings.png" width="200" alt="Settings"> |
| :-: |
| Settings |

## 2048

See [Apps](apps.md#2048).

| <img src="screens/g2048.png" width="200" alt="Game"> | <img src="screens/g2048-new.png" width="200" alt="New game question"> |
| :-: | :-: |
| Game | New game question |

## Pomodoro

See [Apps](apps.md#pomodoro).

| <img src="screens/pomodoro.png" width="200" alt="Ready"> | <img src="screens/pomodoro-focus.png" width="200" alt="Focus session"> | <img src="screens/pomodoro-reset.png" width="200" alt="Reset question"> |
| :-: | :-: | :-: |
| Ready | Focus session | Reset question |

## Stopwatch

See [Apps](apps.md#stopwatch).

| <img src="screens/stopwatch.png" width="200" alt="Stopped"> | <img src="screens/stopwatch-laps.png" width="200" alt="Running, with laps"> |
| :-: | :-: |
| Stopped | Running, with laps |

## Four in a Row

See [Apps](apps.md#four-in-a-row).

| <img src="screens/connect4.png" width="200" alt="Game"> | <img src="screens/connect4-new.png" width="200" alt="New game question"> |
| :-: | :-: |
| Game | New game question |

## Lights Out

See [Apps](apps.md#lights-out).

| <img src="screens/lights.png" width="200" alt="Game"> |
| :-: |
| Game |

## Sokoban

See [Apps](apps.md#sokoban).

| <img src="screens/sokoban-menu.png" width="200" alt="Level menu"> | <img src="screens/sokoban.png" width="200" alt="Level"> |
| :-: | :-: |
| Level menu | Level |

## Mini golf

See [Apps](apps.md#mini-golf).

| <img src="screens/minigolf-menu.png" width="200" alt="Level menu"> | <img src="screens/minigolf-calibrate.png" width="200" alt="Calibration"> | <img src="screens/minigolf-ready.png" width="200" alt="Before the start"> | <img src="screens/minigolf-play.png" width="200" alt="Game"> |
| :-: | :-: | :-: | :-: |
| Level menu | Calibration | Before the start | Game |

## Ring run

See [Apps](apps.md#ring-run).

| <img src="screens/ring-menu.png" width="200" alt="Menu"> | <img src="screens/ring-play.png" width="200" alt="Run"> | <img src="screens/ring-paused.png" width="200" alt="Paused run"> | <img src="screens/ring-over.png" width="200" alt="Game over"> |
| :-: | :-: | :-: | :-: |
| Menu | Run | Paused run | Game over |

## Gravity

See [Apps](apps.md#gravity).

| <img src="screens/gravity-menu.png" width="200" alt="Level menu"> | <img src="screens/gravity-play.png" width="200" alt="Level"> |
| :-: | :-: |
| Level menu | Level |

## Magic Ball

See [Apps](apps.md#magic-ball).

| <img src="screens/magicball.png" width="200" alt="Empty ball"> | <img src="screens/magicball-answer.png" width="200" alt="Answer"> |
| :-: | :-: |
| Empty ball | Answer |

## Walkie-talkie

See [Apps](apps.md#walkie-talkie).

| <img src="screens/talk.png" width="200" alt="No Wi-Fi network"> |
| :-: |
| No Wi-Fi network |

## Noise meter

See [Apps](apps.md#noise-meter).

| <img src="screens/noise.png" width="200" alt="Sound level"> | <img src="screens/noise-calibrate.png" width="200" alt="Calibration"> |
| :-: | :-: |
| Sound level | Calibration |

## Make the pictures

The pictures come from the firmware code. `make screens` builds the shell and the apps for the PC and writes the screens to `docs/screens/`. Run `make build` once before, because the build uses M5GFX from `.pio/libdeps`. The build works only on Linux: it uses the Linux platform of M5GFX and the `--wrap` option of the GNU linker.

- `test/screens/Screens.cpp` sends the input of a tour to the shell and saves the screens. When you add a view, add a step to the tour and the picture to this page.
- `test/screens/Host.cpp` replaces the hardware. The clock shows 9 Dec 2026 10:08 UTC, the battery shows 80 %, the radio has no networks, and NVS is empty at the start. The random numbers have a fixed sequence. Thus each run gives the same files, and a change in a picture shows a change in the user interface.
- The tour does not show the Wi-Fi setup, because it needs a web server.

After you change a screen, run `make screens` and commit the changed pictures.
