#include "LoadAssets.hpp"

// Definiciones de AssetManager

AssetManager::AssetManager(size_t cap) : table(cap, AssetComparator{}, [](const AssetEntry& entry) { return Designar::super_fast_hash(entry.key); }) {}

void AssetManager::insert(const std::string& _Key, const Animation& _anim)
{
    AssetEntry entry{_Key, _anim};
    table.insert(entry);
}

Animation* AssetManager::Search(const std::string& _Key)
{
    // Búsqueda heterogénea eficiente provista por openhash.hpp
    AssetEntry* entry = table.search_by(_Key, [](const std::string& k) { return Designar::super_fast_hash(k); });

    if (entry != nullptr) { return &(entry->animation); }

    return nullptr;
}

AssetManager::~AssetManager()
{
    // Iteramos sobre los elementos ocupados para liberar las texturas de la GPU en Raylib
    for (AssetEntry& entry : table)
    {
        UnloadTexture(entry.animation.texture);
    }
}

// Carga de assets
void LoadAssetsToTable(AssetManager& manager)
{
    // Cargar animaciones base del personaje (escala base de tu rama)
    Image Img = LoadImage("assets/sprites/character/C_MoveSet_Base/C_Backward/C_Backward.png");
    manager.insert("C_Backward", LoadAsset(Img, 9, 4, 1.0f));

    Img = LoadImage("assets/sprites/character/C_MoveSet_Base/C_Walk/C_Walk.png");
    manager.insert("C_Walk", LoadAsset(Img, 12, 2, 1.0f));

    Img = LoadImage("assets/sprites/character/C_MoveSet_Base/C_Walk_UP/C_WalkUP.png");
    manager.insert("C_WalkUP", LoadAsset(Img, 8, 4, 1.0f));

    Img = LoadImage("assets/sprites/character/C_MoveSet_Base/C_Walk_Down/C_WalkDown.png");
    manager.insert("C_WalkDown", LoadAsset(Img, 8, 4, 1.0f));

    Img = LoadImage("assets/sprites/character/C_MoveSet_Base/C_De_Pie/C_De_Pie.png");
    manager.insert("C_Standing", LoadAsset(Img, 7, 7, 1.0f));

    Img = LoadImage("assets/sprites/character/C_MoveSet_Base/C_Punch/C_Punch.png");
    manager.insert("C_Punch", LoadAsset(Img, 10, 1, 1.0f));

    // Cargar animaciones de las armas - Neon Sword Red
    Img = LoadImage("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    manager.insert("NeonSwordRed", LoadAsset(Img, 1, 1, 0.5f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Normal1(Character).png");
    manager.insert("NSR_Normal1(Character)", LoadAsset(Img, 9, 1, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Normal1(Sword).png");
    manager.insert("NSR_Normal1(Sword)", LoadAsset(Img, 9, 1, 0.14f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Normal2(Character).png");
    manager.insert("NSR_Normal2(Character)", LoadAsset(Img, 19, 1, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Normal2(Sword).png");
    manager.insert("NSR_Normal2(Sword)", LoadAsset(Img, 19, 1, 2.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Special1(Character).png");
    manager.insert("NSR_Special1(Character)", LoadAsset(Img, 18, 2, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Special1(Sword).png");
    manager.insert("NSR_Special1(Sword)", LoadAsset(Img, 18, 2, 1.75f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Special1(Circle).png");
    manager.insert("NSR_Special1(Circle)", LoadAsset(Img, 26, 1, 1.1f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Special2(Character).png");
    manager.insert("NSR_Special2(Character)", LoadAsset(Img, 25, 2, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Special2(Sword).png");
    manager.insert("NSR_Special2(Sword)", LoadAsset(Img, 25, 2, 1.3f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Special2(Courteous).png");
    manager.insert("NSR_Special2(Courteous)", LoadAsset(Img, 25, 1, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Ultimate(Character).png");
    manager.insert("NSR_Ultimate(Character)", LoadAsset(Img, 18, 4, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Ultimate(Sword).png");
    manager.insert("NSR_Ultimate(Sword)", LoadAsset(Img, 18, 4, 0.28f));

    Img = LoadImage("assets/sprites/character/Weapons/NSR/NSR_Ultimate(Cinematic).png");
    manager.insert("NSR_Ultimate(Cinematic)", LoadAsset(Img, 44, 3, 1.6f));

    //Plasma Piercer
    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PlasmaPiercer.png");
    manager.insert("PlasmaPiercer", LoadAsset(Img, 1, 1, 0.5f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Normal1(Character).png");
    manager.insert("PP_Normal1(Character)", LoadAsset(Img, 23, 1, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Normal1(PP).png");
    manager.insert("PP_Normal1(PP)", LoadAsset(Img, 23, 1, 2.18f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Normal2(Character).png");
    manager.insert("PP_Normal2(Character)", LoadAsset(Img, 17, 1, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Normal2(PP).png");
    manager.insert("PP_Normal2(PP)", LoadAsset(Img, 17, 1, 2.1f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Special1(Character).png");
    manager.insert("PP_Special1(Character)", LoadAsset(Img, 16, 2, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Special1(PP).png");
    manager.insert("PP_Special1(PP)", LoadAsset(Img, 16, 2, 0.4));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Special2(Character).png");
    manager.insert("PP_Special2(Character)", LoadAsset(Img, 9, 2, 1.0f));

    Img = LoadImage("assets/sprites/character/Weapons/PlasmaPiercer/PP_Special2(PP).png");
    manager.insert("PP_Special2(PP)", LoadAsset(Img, 17, 2, 1.2f));

    //Escenario
    Animation stageAnim = LoadStageAsset("assets/sprites/Maps/Escenario1.png", 12, 8);
    if (stageAnim.texture.id != 0){manager.insert("Escenario1", stageAnim);}
}

Animation LoadAsset(Image& img, int TextureFrames, int FrameSpeed, float ScaleModifier)
{
    // Ahora el tamaño base se multiplica por el modificador (ej: 0.5 para armas)
    float HeightObj = ((float)GetScreenHeight() / 4) * ScaleModifier;

    float Scale = HeightObj / (float)img.height;
    float NewWidth = (float)(img.width * Scale);
    int NewHeight = (int)HeightObj;
    ImageResizeNN(&img, NewWidth, NewHeight);

    Texture2D AnimTexture = LoadTextureFromImage(img);
    SetTextureFilter(AnimTexture, TEXTURE_FILTER_POINT);

    UnloadImage(img);

    Animation Anim = {AnimTexture, TextureFrames, (float)AnimTexture.width / TextureFrames, (float)AnimTexture.height, FrameSpeed};

    return Anim;
}

Animation LoadStageAsset(const char* filePath, int totalFrames, int frameSpeed)
{
    Image img = LoadImage(filePath);
    if (img.data == nullptr || totalFrames <= 0)
    {
        return Animation{ Texture2D{0}, 0, 0.0f, 0.0f, frameSpeed };
    }

    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    UnloadImage(img);

    float frameW = static_cast<float>(tex.width) / static_cast<float>(totalFrames);
    float frameH = static_cast<float>(tex.height);

    return Animation{ tex, totalFrames, frameW, frameH, frameSpeed };
}