# The original: Nigel Mansell's Grand Prix, the +3 disk

What is where in `Nigel Mansell's Grand Prix.dsk`, and how the game works. Addresses are those of the running game. `tools/map/orig.py` turns the disk into that memory and keeps the place in the file of every byte. `tools/map/dis.py BANK ADDRESS ...` lists the code, and `tools/map/map.json` has every item.

## The disk

An extended image with 40 tracks. Track 0 has the boot sector and the sectors of the protection. The other tracks have 9 sectors of 512 bytes, in order. The loader is Speedlock +3. It protects only itself, and the data is plain. An offset in this table counts the bytes of the sectors from track 1 on.

| Offset | Length | RAM bank | Address | What |
|---|---|---|---|---|
| 0x0000 | 0x1200 | | | the loader |
| 0x1200 | 0x1B00 | 5 | 0x4000 | the loading screen |
| 0x2D00 | 0x4A4C | 5, 2 | 0x75A4 | the program. Its first 256 bytes are 0 |
| 0x7800 | 0x3800 | 0 | 0xC000 | the rows of the road, the panel's font, the cars in the mirrors |
| 0xB000 | 0x1B9C | 7, then 5 | 0x5B08 | the pictures of the cars and the signs. The program copies them down from bank 7 |
| 0xCC00 | 0x1000 | 3 | 0xC000 | the dashboard |
| 0xDC00 | 0x3000 | 4 | 0xC000 | the horizons |
| 0x10C00 | 0x0600 | 6 | 0xC000 | the messages of the radio |
| 0x11200 | 0x3200 | 1 | 0xC000 | the menus |

Track 39, sector 5 has the nine saved championships, 64 bytes each. The first byte of an empty one is 0xE5. The rest of the tracks from 18 on is not used.

The program starts at 0x76A4. It calls the menus at 0xC000 in bank 1, sets up the race, and runs the main loop at 0x9A30. The interrupt routine of the ROM ends at 0x5B04, where the program puts a jump to 0x981E.

`check.py` names the bytes that no item has: filling with 0 after most parts, 128 bytes after the dashboard's colours, a run of 280 bytes after the messages, and variables of the menus.

## Pictures

Every picture is plain, with the top row first.

| What | Where | Size |
|---|---|---|
| other cars | pointers at 0x9593 for 7 views, each to 9 sizes of 4 bytes: address, width, height | 21, 17, 15, 12, 10, 8, 5, 3 and 2 rows |
| the player's car | 0x945B, 7 places of the front wheels. 0x9477, 8 pictures of a spin | 21 rows |
| signs | pointers at 0xBED2 for 5 kinds, each to 9 sizes: arrows to the left, LUCAS, PITS, MOBIL, arrows to the right | 21 or 19 rows and less |
| cars in the mirrors | 0xAA3A | 9 sizes |
| horizons | bank 4, 64 bytes by 16 rows, 2K for each of six. The second K is the same, moved by 4 pixels | |
| dashboard | bank 3, 32 bytes by 111 rows, then 416 attributes | |
| panel font | 0xF64C in bank 0, 8 bytes each: ten digits, then the letters. A letter is its clear bits | 4 pixels wide |
| menu font | 0xC39A in bank 1, from character 32. Character 33 is an arrow | 8 x 8 |

A car or a sign has an outline: the first and the last pixel of each row, two bytes (0xA28F, 0xB95C, 0xBBD2, 0xBBE2). The code clears what is between them, then puts the picture's set bits there. So the clear bits inside the outline are black and those outside show the road. From 8 rows on, a car's outline has one more row above the picture. A sign has two runs in a row, for its two posts.

A row of the road is a list of pairs, count and byte. The table at 0xF04C has 4 shifts of 2 pixels, each with 4 phases of the stripes, each with 48 rows. A row has 32 bytes, with the road in its middle.

## Time

The interrupt runs 50 times a second. It does the clocks, the radio, the gauges' needles, the turn of the horizon, the keys and the engine's note. The main loop has no pace of its own: a pass takes 0.07 to 0.16 seconds, 0.092 in the mean. All rates below are in passes unless they say frames.

A pass does, in this order:

| What | Where |
|---|---|
| stripes, start line, pit lane and signs come nearer | 0x98B0 |
| edges of the road, and the drawing of it | 0x8230, 0x8282 |
| the sign, and a crash with it | 0x8C58 |
| the other cars | 0x96EE |
| the player's car, and its spin | 0x92B6 |
| the start | 0x8E43 |
| the course | 0xA08D |
| gears and revs | 0x8826 |
| steering keys | 0x9C45 |
| bends | 0x9B6F |
| the car moves across | 0x8764 |
| the mirrors, and the cars behind | 0xAA2E |
| heat | 0x9FA4 |
| the end | 0x9ACD |

## Controls

O and P steer, A is the gas, Z the brake. A key from SPACE to B, or the fire button, changes the gear: up with the gas, down without. 1 to 4 set the turbo boost. H holds the game, and any key of the game goes on. CAPS SHIFT with SPACE leaves. A Kempston joystick works, and so do 6 to 0.

## The circuits

Tables at 0x7AAC to 0x7B9C, one entry for each of 16 circuits: pointer to the course, laps, horizon, three attributes (two for the horizon, one for the ground: 6 is sand, 4 is grass), length of a lap in three forms, the slowest time that qualifies, the time of the first place on the grid, and litres for 5 laps.

A course is a row of bytes up to 0xFF. A byte is one cell of 32 steps.

- The low half is a bend: 0 for none. Bit 3 is to the left, bits 1 and 2 are how tight it is, bit 0 makes it longer.
- The high half is a sign, 32 steps in front: 3 to 7 on the left, 0xB to 0xF on the right, for the kinds 0 to 4. 1 is the way to the pits, with its sign. 2 is the end of the pit lane.
- 0xFF is the start line. The course starts again.

## Rules

`src/rules` has each of these as a function, with its address.

- **Pace** (0x89F2). The speed gives the passes for a step of the road, from 24 to 1, and the time that a sign needs.
- **Gears** (0x8826). speed = (revs + 15) * gear / 3 - 5, with 2 for 3 in first gear. Revs go to 110. With the gas they grow by 2, by 4 in neutral. The passes between two steps grow with the gear, the revs and the speed, and shrink with the boost. Above 210 + 8 * boost the car does not go faster. A new gear takes the revs that keep the speed, in one pass, and 20 frames before the next change.
- **Steering** (0x9C45, 0x8764). The wheel has 16 places, 8 is straight. A table gives the way across for each. On the grass, from 70 on, the revs fall.
- **Bends** (0x9B8E). A bend comes 2 rows nearer in each step, stays for 8 or 20 steps, then opens by an eighth of its width in each step, and goes. The shift of a row is the square of the rows from the bend's start, over its width. Two bends can be there at once. The wait of the second is that of the first: a fault.
- **The push of a bend** (0x90E1) moves the car to the outer side by 2 * tight * force / time. From speed 100 on, a wheel that is not turned enough and tyres that are worn give a spin.
- **A spin** (0x9210) ends the race after 20 steps. The player can stop it: no gas, no brake, fewer revs, the right steering key and the picture of the car that looks forward.
- **Tyres.** One and a half times the laps of the race. Each lap takes as many as the boost. The pits change them.
- **Edges** (0x8230). Row n, from the horizon, is moved by (n + 1) * place / 64 and both bends, in 2 pixels.
- **Fuel** (0x80D8). Each second takes (revs + 30) * 8 / 600 hundredths, twice that with the gas, and once more for each step of boost over 1. When the tank is empty, a shake of the wheel gives one more litre, once.
- **Heat** (0x9FA4). Oil, water, turbo and boost are hot from 33 to 40. A hot part takes revs away at random, and low oil pressure stops the engine. The message for that is never seen, because the engine is off first: a fault. A bar of 41 is not hot: a fault.
- **Other cars** (0xB0C0). Each has a place of so many steps in front of the player, a lane from -5 to 6, and a speed. The gap in speed gives the passes for one step. They slow down in bends by the course, grow back to their own top speed, go round each other and stop once for tyres. A car near the player brakes in place of a crash.
- **The order of the race** is counted when a car goes by. The results use the steps in front that each car won since the start. The place on the grid should be their first value, but the dashboard is drawn over it: a fault.
- **Behind the player** a car looks at others only when its speed is less than 29. The number is a distance in the same routine for the cars in front: a fault.
- **Qualifying.** A lap to warm up and three laps. The best time must be under the circuit's limit. Each second over the time of the first place is one place on the grid.
- **The start.** 30 seconds of red, with messages, then green. A car that moves in red restarts the race, and the third time is the end of it.
- **Average speed** (0x801E) takes four fifths of a second for each second, so it is too high: a fault.
- **Points.** 9, 6, 4, 3, 2 and 1 for the first six.
- **Random numbers** are the Z80's register R.

## The view

- Row n of 48 is at line 32 + n. The table at 0x83D4 gives the rows for a car that is so many steps in front, 0x8440 for the start line and the signs, 0x8490 for the pit lane.
- The half width of the road is 2n + 6 pixels, so a lane is a part of that. x = 128 - 2 * edge + lane * (2n + 6) / 8.
- The view of another car is 3 from behind, and 0 to 6 when a bend or its place turns it. On a straight, the original takes the row for this from a register that another car left behind. The look of a car on a straight is so not fixed: a fault. The new game takes the car's own row.
- The horizon has 128 places of 4 pixels. A bend turns it.
- A mirror is half of a view of 64 pixels by 13 rows. The road in it moves with the car's place.

## The dashboard

| What | Where on the screen |
|---|---|
| speed, lap time, average, best lap | lines 144, 152, 160, 168, from pixel 84 |
| fuel, use in a minute, range, distance to the end | the same lines, from pixel 180 |
| fuel, oil temperature, oil pressure | bars at lines 92, 107 and 122, from pixel 59 |
| water, turbo temperature, turbo boost | bars at the same lines, from pixel 155 |
| revs | a needle from 128, 104. Its end is in the table at 0xAE18, a pair for 2 revs |
| lamps | attributes: hot oil, hot turbo, too much boost, ignition |
| gear | attributes from 0x5A5D |
| radio | line 176, 42 characters |

## The radio

A message is text up to 0xFF, two characters in each frame from the right, 8 pixels a frame. It stops in the middle for 100 frames, or 16 in the countdown, and goes. 0x80 in a text is the number of seconds. A message can have two parts. One message can wait, and others are lost. The text starts at 0xC000 of bank 6.

## Sound

The AY, by the interrupt. The envelope is the engine: its period is the note, its shape 8 when the revs grow and 12 when they fall. The three tones have 4, 8 and 3 times the period. The note goes to that of the revs (0xB01B, by revs / 2) by one at a time. The boost sets bits of the mixer. A crash is noise with one envelope of its own for 5 frames. There is no music.

## The menus

Bank 1. 0xC00F main menu, 0xD16C practice, 0xD2AA a new championship with the player's name, 0xD355 a circuit, 0xD62E results and the table, 0xD7F7 save, 0xD97D restore. The keys come from the table at 0xC1D2. The mode in 0x801D says what the race is: 0 free practice, 0x0F practice in a championship, 0x80 qualifying, 0xFF race, 0xF8 a race that ended early, 0xF0 left by the player.
