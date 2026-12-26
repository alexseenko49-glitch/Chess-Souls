# Chess Souls: shared contract

3D souls-like where every character is a chess piece. C++20, own "Chess Engine" on OpenGL 3.3 core. Targets Windows (MinGW cross-build, static) and Linux.
Headers `engine/*/*.h`, `models/models.h`, `world/level.h` are the contract: do not change existing signatures; additions are OK if source compatible.
Characters have NO eyes, mouths, legs or arms: just polished stone chess pieces; weapons float beside them. All player-facing text is RUSSIAN.

## Ownership (edit only your files)
- 3D agent: `engine/gfx/*`, `engine/shaders/*` (except `ui*`), `models/*.cpp`, `tests/view_*.cpp`
- Texture agent: `tools/textures/*`, `assets/textures/*`, `assets/ui/*`, `assets/fonts/*`, `engine/ui/*`, `engine/shaders/ui*`, `tests/ui_*.cpp`
- Code agent: `game/*`, `engine/audio/*`, `tests/sim_*.cpp`
- Lead: everything else (`world/*`, `assets/voice/*`, CMakeLists, docs). Only the lead runs git. Report wanted contract changes to the lead.
Use your OWN build dir (`build-3d`, `build-tex`, `build-code`) and build only your targets, other people's files may be mid-edit. The machine has 4 cores shared: use `ninja -j2`.
GL headless test: `xvfb-run -a -s "-screen 0 1280x720x24" ./prog` (llvmpipe software GL, slow: use small sizes and few frames). LOOK at your screenshots with Read.

## Materials
`assets/textures/<name>_albedo.jpg` (sRGB), `<name>_normal.png` (OpenGL +Y), `<name>_orm.jpg` (R=AO, G=roughness, B=metallic), 1024x1024 seamless.
`assets/textures/materials.txt`: one per line `name metresPerTile normalStrength emissiveR emissiveG emissiveB`, `#` comments. Shader uv = mesh uv(metres) * uvScale / metresPerTile.
Names: white_marble black_marble castle_stone(block wall) castle_stone_dark(old mossy blocks) cobblestone floor_tiles(worn slabs) chess_floor(2x2 black/white marble tiles, 2 m per cell => 4 m per tile)
wood planks roof_tiles plaster(timber-less wall) iron steel gold stone_rough(rock, broken sword) grass dirt cloth_red cloth_blue cloth_black cloth_white bark leaves(opaque) hay fire(emissive) window_glow(emissive) rune_glow(emissive blue-gold) water
Missing files must not crash: renderer falls back to a flat neutral colour.

## Scale
Player pawn 1.6 m tall, collision radius 0.42. City pieces 1.6-2.2 m. Rook guards 2.4 m. Bosses: rook 16 m (~10x player), bishop 14, knight 13, queen 16, king 18 m tall.

## Marker ids (world -> game)
tower: `player_start`, `crate_0..5` (breakable crates; crate_0..4 random coins/potion, one is empty), `broken_sword` (pickup), `tower_exit`(trigger), `guard_0`,`guard_1` (rooks with axes), `boss_rook` (spawn), `arena_rook` (trigger, half = arena extents, starts fight), `shrine_0`,`shrine_1`, `exit_bishop_city`(trigger -> bishop_city/entry). Dynamics: `castle_gate` (opens when both guards dead), `arena_gate`(closes behind player during boss), `stairs_rubble` (hidden until rook dies; collapsed stairs), `stairs_intact` (visible until rook dies), `city_gate` (opens when rook dies).
bishop_city: `entry`, `merchant_rook`(knife seller, quest), `npc_pawn_0..7`, `npc_knight_0..3`, `npc_bishop_0..3` (black civilians, wander), `shrine_0`, `bishko_door`(trigger), `boss_bishop`, `arena_bishop`, `rook_drop`, `shrine_1`, `exit_knight_queen`. Dynamics: `arena_gate`, `exit_gate`(opens when bishop dies).
knight_queen: `entry`, `boss_knight`, `arena_knight`, `merchant_bishop`(white bishop: armor + sword), `boss_queen`, `arena_queen`, `shrine_0..2`, `guard_0..3`(some black pawns/rooks on the bridge), `exit_king_city`. Dynamics: `arena_gate_knight`,`gate_knight`,`arena_gate_queen`,`gate_queen`.
king_city: `entry`, `npc_*` as above, `merchant_pawn`(potions, knives), `shrine_0`,`shrine_1`, `guard_0..3`, `boss_king`, `arena_king`. Dynamics: `castle_gate`(opens when guards dead), `arena_gate`.
menu: `menu_pawn` (pos,yaw of pawn), `menu_cam`, `menu_cam_target`.

## Voice ids (assets/voice/<id>.mp3, made by lead; must be null-safe when missing). Subtitle text is EXACTLY the text below
narrator_intro «Ты просыпаешься в темноте. Белая пешка в королевстве чёрных фигур. Без имени. Без меча.»
narrator_sword «Каменный меч. Сломан... но это всё же меч.»
narrator_guards «Две чёрные ладьи стерегут замок. Другого пути нет.»
rook_boss_intro «Белая пешка... в моём замке? Я раздавлю тебя!»
rook_boss_death «Моя... башня... пала...»
merchant_rook_hello «Эй, белая. Ножи нужны? Острые, как эндшпиль.»
merchant_rook_offer «Слушай, у меня есть для тебя предложение за 450 ChessCoin... Устрани чёрного слона огромного на башне Bishko.»
merchant_rook_yes «Вот это ход! Башня Bishko, за рынком. Возвращайся живой.»
merchant_rook_no «Тогда нам не о чем больше говорить. Проваливай.»
bishop_boss_intro «Ооо, ты пришёл устранить меня по заказу чёрной ладьи? Я её уже схватил и похитил! Я тебя также буду похищать!»
bishop_boss_death «Диагональ... оборвалась...»
merchant_rook_thanks «Ты спас меня! Вот, держи, как договаривались: 450 ChessCoin.»
knight_boss_intro «Никто не уйдёт от моего прыжка!»
knight_boss_death «Последний... прыжок...»
merchant_bishop_hello «Не бойся, я белый слон. Броня и меч, для той, кто дойдёт до короля.»
merchant_bye «Удачной партии.»
queen_boss_intro «Я хожу, куда захочу. А ты... лишь пешка.»
queen_boss_death «Ферзь... разменян...»
king_boss_intro «Пешка дошла до последней горизонтали? Здесь ты и умрёшь!»
king_summon «Пешки, ко мне!»
king_boss_death «Шах... и мат...»
narrator_victory «Король пал. Партия окончена. Пешка дошла до конца.»
narrator_death «Пешка пала.»
bishop_boss_intro_alt (if the quest was refused / never taken) «Ооо, ещё одна белая пешка? Чёрную ладью я уже похитил! Я тебя также буду похищать!»
