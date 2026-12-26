#pragma once
#include "../engine/core/mesh.h"
namespace models {
using namespace ce;
enum class Piece { Pawn, Rook, Knight, Bishop, Queen, King };
// Pieces: Staunton shape, base centre at origin, total height EXACTLY 1.0 (y 0..1), front = +Z. NO eyes, mouth, legs, arms.
// Relative footprint radius (at height 1): see pieceRadius. material: "white_marble" or "black_marble" (+ "gold" trim allowed for queen/king/bosses)
ModelData makePiece(Piece p,bool white,int detail=2 /*0 far,1 npc,2 player/boss*/,bool boss=false /*boss: worn, cracked, ornate trim*/);
float pieceRadius(Piece p);                    // of base, at height 1.0
// Real-size items in metres. Weapons: grip at origin, blade/head pointing +Y, flat side facing +Z.
// names: broken_sword(stone, snapped blade ~0.8m) stone_sword steel_sword(merchant's) axe knife armor_pawn(shell that fits OVER makePiece(Pawn) of height 1.0)
//        shield
ModelData makeItem(const std::string& name);
// Real-size props in metres; origin at base centre, front +Z.
// names: crate crate_broken barrel chest torch(wall, back at z=0) brazier banner_black banner_white stall_red stall_blue stall_knives lamp_post well
//        house_a house_b house_c (city houses ~7x6x9m, footprint centred) tree_dead tree bush rock_a rock_b rubble(pile ~5m) statue_king
//        chessboard_shrine (checkpoint: small stone pedestal with a floating glowing chess clock ~1.4m) cart fountain bench hay pot
//        gate_door(double door leaf set 6w x 8h, closed, 0.5 thick) portcullis(6w x 8h iron grid) window_arch(1.6x3 lit emissive window, back z=0) throne
ModelData makeProp(const std::string& name);
Vec3 propHalfExtents(const std::string& name); // half size of collision box (centre at y=half.y); {0,0,0}= no collision
}
