# Manual (acceptance) test coverage: what to cover

Scratch notes for step 4.2. The final log goes to `tests/MANUAL_TESTS.md`. Keep the
columns, fill in "Actual result" and "Pass/Fail" while you play.

Things that cannot be automated and therefore belong here: the notcurses renderer, the
notcurses input handler (kitty keyboard protocol), the menus as the user sees them, the real
terminal (restore on exit, resize). Everything else is already covered by `make test`.

## Table layout for `MANUAL_TESTS.md`

| ID | Feature | Precondition | Steps | Expected result | Actual result | Pass/Fail |
|---|---|---|---|---|---|---|

## Rows to write (one or more per bullet)

### Start and menus
- **AT-01** Start menu shows: New game, Replay last seed (with the saved seed number), Exit.
- **AT-02** `1` starts a new game with a random seed; the seed is written to `last_seed.txt`.
- **AT-03** `2` replays the last seed: same map and enemy positions as the run before.
  Precondition: a seed is saved.
- **AT-04** With no saved seed (delete `last_seed.txt`), item 2 reads "(none saved)" and `2`
  does nothing.
- **AT-05** `3` and `x` leave the game from the start menu.
- **AT-06** Difficulty menu: `1` Easy, `2` Normal, `3` Hard; `x` leaves. Check that the chosen
  difficulty is actually felt (enemy health and damage differ, see AT-14).

### Movement and input
- **AT-07** `w` / `s` move forward / back while held and stop on release (needs the kitty
  keyboard protocol, so test in a terminal that has it, e.g. kitty or foot).
- **AT-08** `a` / `d` strafe left / right, perpendicular to the view direction.
- **AT-09** `q` / `e` turn left / right (and `j` / `l`, which do the same); no position change
  while turning only.
- **AT-10** Holding two keys at once (forward + turn, forward + strafe) works.
- **AT-11** Walls block movement; sliding along a wall works; no walking through walls or
  enemies.
- **AT-12** Key release is honored: no "stuck key" after releasing, after alt-tabbing, or after
  a menu closes.

### Combat, HUD
- **AT-13** `i` shoots; holding it repeats at roughly the 0.3 s cooldown; the viewmodel
  (weapon art) reacts with the muzzle flash.
- **AT-14** A shot at an enemy in view lowers its health (enemy dies after enough hits); a shot
  at a wall or past an enemy hidden by a wall does not hit.
- **AT-15** Enemies notice you and attack; the health bar shrinks by the right amount per hit
  and never goes below empty.
- **AT-16** Damage flash appears when you are hit and disappears after a short time.
- **AT-17** Minimap: the arrow points where you look and turns with you; walls shown as `#`;
  living enemies shown as `e`; dead enemies disappear; the window scrolls near the map edge.
- **AT-18** Boss state display changes with the boss: idle, chase, attack.
- **AT-19** Distance shading: walls and enemies get visibly darker with distance.
- **AT-20** Both wall themes (`#` and the tnt wall) appear on a map.

### End of a run
- **AT-21** Kill every enemy: the "YOU WON" box appears; the last frame stays behind it.
- **AT-22** Die: the "YOU DIED" box appears; enemies and player stop moving.
- **AT-23** `r` on the end screen restarts with the **same seed** (same map and spawns), a
  fresh health bar and a fresh HUD.
- **AT-24** `x` on the end screen quits.
- **AT-25** `x` quits during play, in the start menu and in the difficulty menu.

### Terminal
- **AT-26** After quitting with `x`, the terminal is back to normal: cursor visible, normal
  typing and echo work, no leftover keyboard mode (type something in the shell; arrow keys
  behave).
- **AT-27** Terminal resize while playing and in the menus: record what happens (crash, garbled
  frame, or fine). Report it honestly, even if it fails.
- **AT-28** Terminal that is too small: record what the game does at start and when the window
  shrinks.
- **AT-29** A terminal without the kitty keyboard protocol: record the behavior (keys stuck or
  not working).
- **AT-30** Run for several minutes: no visible flicker, no slowdown, log files in `logs/`
  stay sane.

## UX section (the guide asks for it)

Short written answers, with a yes/no and a sentence each:
- Are the controls discoverable from the start screen? (Right now the start menu does not list
  `w a s d q e i`. That is likely a "no".)
- Is the HUD readable at 80x24, at a larger size, on a light and on a dark terminal theme?
- Is the damage flash distinguishable without relying on color alone?
- Is the end screen clear (what happened, what to press)?
- Is the minimap legible, and are the enemy and player symbols distinct?
- Is feedback given for a shot (muzzle flash, hit)? Can you tell when you hit an enemy?
- Accessibility: contrast, no required color perception, no flashing faster than a few Hz,
  all functions reachable from the keyboard.

## Notes for the log header

- Date, tester, machine, terminal emulator and version, `TERM`, screen size, build (`make` or
  `make debug`), git commit.
- A short statement of what is intentionally not covered by hand: logic already checked by
  `make test` (map generation, entity logic, controllers, presenters, scene builder, engine
  frame, headless playthrough).
