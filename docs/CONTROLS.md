# Controls

| | Controller | Keyboard |
|---|---|---|
| Move | D-pad, left stick | A / D, Left / Right |
| Jump (joystick up) | A / Cross, and up on the D-pad or stick | W, Up |
| Fire | X / Square, B / Circle | Space, Ctrl |
| Start, confirm on the game's screens | A / Cross | Enter, Space |
| The game's own pause (RUN/STOP): press again to carry on | Back / Select | P |
| While the game is paused: give up the game | | Q |
| While the game is paused on a torture screen: start it again (costs a life) | | R |
| The port's pause menu | Start | Esc |
| Fullscreen | | F11, Alt+Enter |
| SID 6581 / 8580 | | F10 |
| Problem report (saves the machine state) | | F12 |

Up on the stick or D-pad jumps as on the original joystick. Set `up_jumps = 0` in `creatures2.ini` (or "UP ON STICK
JUMPS" in the pause menu) to jump only with the jump button.

On the original, moving the joystick also ends the game's pause; that still works. If the stick is held when you
pause, it is ignored until you let go of it.

All bindings are in `creatures2.ini`: `[keyboard]` takes SDL key names, `[controller]` takes SDL button names
(`a b x y back start leftshoulder rightshoulder dpup dpdown dpleft dpright lt rt`, and also `Cross Circle Square
Triangle LB RB LT RT`). Several per action, separated by commas.
