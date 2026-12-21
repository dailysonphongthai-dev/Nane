# v1.5.1
- Added: Windows (PC) support, the same .geode file now works on both PC and Android

# v1.5.0
- Added: "Number style" setting, works together with any click mode (Every click or Occasional):
  - Random (default): every number from the range is equally likely
  - Realistic: numbers follow a bell curve, mostly the middle rows (4-5, 5-6), rarely the very low or very high ones, which looks a lot more like a real player
  - Sloppy: mostly high numbers, but about 1 in 8 clicks drops to the lowest number (row 0-1), so you get the sudden deep ding
- Note: "Always 1" still gives 1 every click, whatever the number style is

# v1.4.1
- Changed: reworked dual mode handling, so both icons are counted however the game reports the click, and never twice for the same click
- Added: "Show debug info" setting, shows a small notification on every click with how the game reported it (useful for reporting dual mode problems, leave it off normally)

# v1.4.0
- Changed: the ding pitch now centers on row 4-5 (the original sound). Rows above it go up in pitch, rows below it drop much faster, so the 0-1 ding is a lot deeper
- Added: dual mode support, both icons now count (each one gets its own ring, number, ding and counter entry)
- Added: 2-player mode support, each player counts for their own icon
- Changed: cube clicks in mid-air (while jumping or after being bounced) no longer count, unless the click actually does something like hitting an orb
- Added: "Ring appearance" setting: "Zoom (default)" zooms the ring in, "Instant" shows it immediately with no zoom
- Added: black outline around the ring and around its inner circle
- Added: "Number size" setting, and the number is now a bit bigger by default

# v1.3.0
- Added: releasing the button while in wave now counts as a click (ding, ring, number, counter table)
- Added: "Count wave releases" setting, so you can turn this off
- Added: proper changelog

# v1.2.1
- Fixed: the ding played with a noticeable delay because the sound had about 177 ms of silence at the start. The silence is now trimmed, so the ding starts almost instantly (this was even worse on low rows, where the pitch drop stretched the silence)

# v1.2.0
- Added: "Click mode" setting, pick one of:
  - Every click (default): shows on every click
  - Occasional (about 1-5s): only shows now and then, with a random 1-5 second wait between each one
  - Always 1: every click gives 1 (row 0-1)
- Changed: all settings are now in English
- Changed: counter rows now count the upper number, so 1 goes to row 0-1, 2 goes to row 1-2, 3 goes to row 2-3 and so on
- Improved: the ding is preloaded and is now played first on every click, to cut down delay

# v1.1.1
- Changed: the ding now uses a custom sound (embedded in the mod, no extra files needed)
- Changed: the ding gets lower in pitch the lower the row, the top row (8-10) plays the original sound
- Changed: ring is now smaller and thicker, with the number on its left, like the reference video
- Fixed: a possible crash caused by fading the ring with an unsupported effect

# v1.1.0
- Added: counter table on the left (0-1, 1-2, 2-3, 3-4, 4-5, 5-6, 6-8, 8-10) with a color for each row
- Added: the ring and number stay where you clicked while the level keeps moving, and disappear after 2 seconds, on death or on restart
- Added: the ring and number use the same color as their row in the table
- Added: 8 different ding pitches, one for each row
- Added: "Decimal numbers" setting (shows numbers like 6.520)
- Added: "Show counter table", "Minimum number", "Maximum number" and "Ring size" settings

# v1.0.0
- Initial release: every click plays a ding and shows a ring with a random number
