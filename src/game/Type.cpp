#include "game/Type.hpp"

// Mapeia cada enumerador de tipo elemental para sua representação textual na HUD
const char* typeName(Type type) {
    switch (type) {
        case Type::Normal:   return "Normal";
        case Type::Fire:     return "Fogo";
        case Type::Water:    return "Agua";
        case Type::Electric: return "Eletrico";
        case Type::Grass:    return "Planta";
        case Type::Ice:      return "Gelo";
        case Type::Fighting: return "Lutador";
        case Type::Poison:   return "Venenoso";
        case Type::Ground:   return "Terrestre";
        case Type::Flying:   return "Voador";
        case Type::Psychic:  return "Psiquico";
        case Type::Bug:      return "Inseto";
        case Type::Rock:     return "Pedra";
        case Type::Ghost:    return "Fantasma";
        case Type::Dragon:   return "Dragao";
        case Type::Dark:     return "Sombrio";
        case Type::Steel:    return "Aco";
        case Type::Fairy:    return "Fada";
        case Type::None:     return "";
    }
    return "";
}
