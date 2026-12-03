/*
 * external_impl.cpp - Implementação das bibliotecas header-only.
 *
 * cgltf.h e stb_image.h só trazem o código das funções se o #define
 * *_IMPLEMENTATION aparecer em EXATAMENTE UM arquivo .cpp. Todos os outros
 * arquivos apenas incluem o header (sem o define).
 */
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
