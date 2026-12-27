#include "game.h"
namespace cs {
struct V{const char*id,*who,*text;};
static const V voices[]={
{"narrator_intro","","Ты просыпаешься в темноте. Белая пешка в королевстве чёрных фигур. Без имени. Без меча."},
{"narrator_sword","","Каменный меч. Сломан... но это всё же меч."},
{"narrator_guards","","Две чёрные ладьи стерегут замок. Другого пути нет."},
{"rook_boss_intro","Чёрная Ладья","Белая пешка... в моём замке? Я раздавлю тебя!"},
{"rook_boss_death","Чёрная Ладья","Моя... башня... пала..."},
{"merchant_rook_hello","Ладья-торговка","Эй, белая. Ножи нужны? Острые, как эндшпиль."},
{"merchant_rook_offer","Ладья-торговка","Слушай, у меня есть для тебя предложение за 450 ChessCoin... Устрани чёрного слона огромного на башне Bishko."},
{"merchant_rook_yes","Ладья-торговка","Вот это ход! Башня Bishko, за рынком. Возвращайся живой."},
{"merchant_rook_no","Ладья-торговка","Тогда нам не о чем больше говорить. Проваливай."},
{"bishop_boss_intro","Чёрный Слон","Ооо, ты пришёл устранить меня по заказу чёрной ладьи? Я её уже схватил и похитил! Я тебя также буду похищать!"},
{"bishop_boss_intro_alt","Чёрный Слон","Ооо, ещё одна белая пешка? Чёрную ладью я уже похитил! Я тебя также буду похищать!"},
{"bishop_boss_death","Чёрный Слон","Диагональ... оборвалась..."},
{"merchant_rook_thanks","Ладья-торговка","Ты спас меня! Вот, держи, как договаривались: 450 ChessCoin."},
{"knight_boss_intro","Чёрный Конь","Никто не уйдёт от моего прыжка!"},
{"knight_boss_death","Чёрный Конь","Последний... прыжок..."},
{"merchant_bishop_hello","Белый Слон","Не бойся, я белый слон. Броня и меч, для той, кто дойдёт до короля."},
{"merchant_bye","Белый Слон","Удачной партии."},
{"queen_boss_intro","Чёрный Ферзь","Я хожу, куда захочу. А ты... лишь пешка."},
{"queen_boss_death","Чёрный Ферзь","Ферзь... разменян..."},
{"king_boss_intro","Чёрный Король","Пешка дошла до последней горизонтали? Здесь ты и умрёшь!"},
{"king_summon","Чёрный Король","Пешки, ко мне!"},
{"king_boss_death","Чёрный Король","Шах... и мат..."},
{"narrator_victory","","Король пал. Партия окончена. Пешка дошла до конца."},
{"narrator_death","","Пешка пала."}};
const char* voiceText(const std::string& id){ for(auto&v:voices) if(id==v.id) return v.text; return ""; }
const char* voiceSpeaker(const std::string& id){ for(auto&v:voices) if(id==v.id) return v.who; return ""; }
std::string levelTitle(const std::string& id){
  if(id=="tower") return "Заброшенная башня"; if(id=="bishop_city") return "Bishop City"; if(id=="knight_queen") return "Башня Коня и Башня Ферзя";
  if(id=="catacombs") return "Катакомбы Битых Фигур"; if(id=="forest") return "Лес Вилок"; if(id=="mines") return "Каменоломни"; if(id=="clock") return "Часовая башня"; if(id=="colosseum") return "Колизей";
  if(id=="king_city") return "King City, столица"; return "Chess Souls"; }
const std::vector<BossDef>& bossDefs(){ static const std::vector<BossDef> d={
{"rook","boss_rook","arena_rook","Чёрная Ладья, Страж Замка",Piece::Rook,16,1000,"rook_boss_intro","rook_boss_death","arena_gate","city_gate",100,5.0f,0.85f},
{"bishop","boss_bishop","arena_bishop","Чёрный Слон, Хозяин башни Bishko",Piece::Bishop,14,3000,"bishop_boss_intro","bishop_boss_death","arena_gate","exit_gate",120,5.5f,1.1f},
{"knight","boss_knight","arena_knight","Чёрный Конь, Гроза Мостов",Piece::Knight,13,5000,"knight_boss_intro","knight_boss_death","arena_gate_knight","gate_knight",250,6.0f,0.72f},
{"queen","boss_queen","arena_queen","Чёрный Ферзь, Владыка Доски",Piece::Queen,16,8000,"queen_boss_intro","queen_boss_death","arena_gate_queen","gate_queen",300,6.5f,1.4f},
{"king","boss_king","arena_king","Чёрный Король",Piece::King,18,10000,"king_boss_intro","king_boss_death","arena_gate","",500,5.5f,1.12f}}; return d; }
const BossDef* bossDef(const std::string& m){ for(auto&d:bossDefs()) if(m==d.marker||m==d.key) return &d; return nullptr; }
float lyingAngle(Piece p){ return p==Piece::Bishop?1.69f:p==Piece::Knight?1.545f:p==Piece::Rook?1.62f:1.645f; }
const char* actName(Act a){ switch(a){ case Act::Stomp:return "stomp"; case Act::TiltSlam:return "tiltslam"; case Act::Sweep:return "sweep"; case Act::Ram:return "taran"; case Act::Ricochet:return "ricochet";
  case Act::DiagonalWind:return "diagonal_wind"; case Act::SuperAttack:return "super_attack"; case Act::Jump:return "jump"; case Act::TripleJump:return "triple_jump"; case Act::ExtremeRam:return "extreme_ram";
  case Act::SuperJump:return "super_jump"; case Act::Summon:return "summon"; case Act::Whirlwind:return "whirlwind"; default:return ""; } }
}
