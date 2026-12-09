/*
 * Type.hpp - Tipos elementais dos Pokémon e dos golpes.
 *
 * Define a enumeração dos 18 tipos elementais e a função typeName(), que
 * converte cada tipo para seu nome em português sem acentuação (necessário
 * para a conversão em maiúsculas byte a byte realizada pela HUD).
 */
#pragma once

enum class Type {
    Normal, Fire, Water, Electric, Grass, Ice, Fighting, Poison, Ground,
    Flying, Psychic, Bug, Rock, Ghost, Dragon, Dark, Steel, Fairy,
    None   // Indica ausência de segundo tipo elemental
};

// Retorna o nome do tipo em português (sem acentos) para exibição e cor na HUD
const char* typeName(Type type);
