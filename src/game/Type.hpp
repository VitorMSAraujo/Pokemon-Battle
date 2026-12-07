/*
 * Type.hpp - Tipos elementais dos Pokémon e dos golpes.
 *
 * typeName() devolve o nome em português que aparece na HUD (e que a HUD usa
 * para escolher a cor do golpe). Os nomes saem sem acento de propósito: a HUD
 * escreve o tipo em maiúsculas byte a byte, e acento ficaria minúsculo.
 */
#pragma once

enum class Type {
    Normal, Fire, Water, Electric, Grass, Ice, Fighting, Poison, Ground,
    Flying, Psychic, Bug, Rock, Ghost, Dragon, Dark, Steel, Fairy,
    None   // "sem segundo tipo"
};

const char* typeName(Type type);
