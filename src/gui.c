// Copyright (c) 2025 Aleksandr Bocharov
// SPDX-License-Identifier: MIT
// 2026-12-11
// https://github.com/Aleksandr3Bocharov/refalabeinsteinpuzzle

//====================================================================
// Модуль "gui" (GUI raygui raylib версия)
//====================================================================

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui/raygui.h"
#undef RAYGUI_IMPLEMENTATION

#include "gui.h"
#include "embedded.h"

static const int screenWidth = 1300;
static int screenHeight = 820;

static Font cyrillicFont;
static float sizeCyrillicFont = 0.0f;

// The font DejaVu Sans and the texts of the licenses are embedded in the program (embedded.h is made by fonts/embed_font.c),
// so the program needs no files at run time. The font is built from the embedded table of the glyphs and the embedded atlas
// (PNG in Base64) in the same way as raylib builds a font from a .fnt file.
static Font load_CyrillicFont(void)
{
    int pngSize = 0;
    unsigned char *const png = DecodeDataBase64((const unsigned char *)embeddedFontAtlas, &pngSize);
    const Image atlas = LoadImageFromMemory(".png", png, pngSize);
    MemFree(png);
    if (atlas.data == NULL)
        return GetFontDefault();
    Font font = {0};
    font.baseSize = embeddedFontBaseSize;
    font.glyphCount = embeddedFontGlyphCount;
    font.glyphPadding = 0;
    font.texture = LoadTextureFromImage(atlas);
    font.recs = (Rectangle *)MemAlloc((unsigned int)embeddedFontGlyphCount * (unsigned int)sizeof(Rectangle));
    font.glyphs = (GlyphInfo *)MemAlloc((unsigned int)embeddedFontGlyphCount * (unsigned int)sizeof(GlyphInfo));
    for (int i = 0; i < embeddedFontGlyphCount; i++)
    {
        const T_EMBEDDED_GLYPH *const glyph = &embeddedFontGlyphs[i];
        font.recs[i] = (Rectangle){(float)glyph->x, (float)glyph->y, (float)glyph->width, (float)glyph->height};
        font.glyphs[i].value = glyph->value;
        font.glyphs[i].offsetX = glyph->offsetX;
        font.glyphs[i].offsetY = glyph->offsetY;
        font.glyphs[i].advanceX = glyph->advanceX;
        font.glyphs[i].image = ImageFromImage(atlas, font.recs[i]);
    }
    UnloadImage(atlas);
    return font;
}

// The texts of the licenses, as lines: the license of the program, the thanks to raylib and raygui and the license of the font.
static char *licenseText = NULL;
static const char **licenseLines = NULL;
static int licenseLineCount = 0;

static void license_Prepare(void)
{
    if (licenseText != NULL)
        return;
    const char *const programHeader = "Программа RefalABEinsteinPuzzle распространяется по лицензии MIT:\n\n";
    const char *const thanks = "\nВ программе используются raylib и raygui (лицензия zlib/libpng, Ramon Santamaria).\n";
    const char *const fontHeader = "\nШрифт DejaVu Sans встроен в программу. Лицензия шрифта:\n\n";
    const size_t size = strlen(programHeader) + strlen(embeddedLicenseProgram) + strlen(thanks) + strlen(fontHeader) + strlen(embeddedLicenseFont) + 1;
    licenseText = (char *)MemAlloc((unsigned int)size);
    snprintf(licenseText, size, "%s%s%s%s%s", programHeader, embeddedLicenseProgram, thanks, fontHeader, embeddedLicenseFont);
    licenseLineCount = 1;
    for (const char *c = licenseText; *c != '\0'; c++)
        if (*c == '\n')
            licenseLineCount++;
    licenseLines = (const char **)MemAlloc((unsigned int)licenseLineCount * (unsigned int)sizeof(const char *));
    int line = 0;
    licenseLines[line++] = licenseText;
    for (char *c = licenseText; *c != '\0'; c++)
        if (*c == '\n')
        {
            *c = '\0';
            licenseLines[line++] = c + 1;
        }
}

// The screen of the licenses (F1 on any screen of the program). The keys Up, Down, PageUp, PageDown and the wheel of
// the mouse scroll the text, F1, Esc and Enter close it. A low window is made higher while the licenses are shown.
static void license_Show(void)
{
    license_Prepare();
    const int windowHeight = GetScreenHeight();
    const int height = windowHeight < 600 ? 600 : windowHeight;
    if (height != windowHeight)
        SetWindowSize(screenWidth, height);
    const float fontSize = (float)cyrillicFont.baseSize + 1.0f;
    const float lineHeight = fontSize + 5.0f;
    const int visibleLines = (int)(((float)height - 70.0f) / lineHeight);
    const int lastFirstLine = licenseLineCount > visibleLines ? licenseLineCount - visibleLines : 0;
    int firstLine = 0;
    bool ready = false; // the key F1 that has opened the screen is still pressed in the first frame
    bool exitWindow = false;
    while (!exitWindow && !WindowShouldClose())
    {
        if (ready && (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)))
            exitWindow = true;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN))
            firstLine++;
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP))
            firstLine--;
        if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressedRepeat(KEY_PAGE_DOWN))
            firstLine += visibleLines - 1;
        if (IsKeyPressed(KEY_PAGE_UP) || IsKeyPressedRepeat(KEY_PAGE_UP))
            firstLine -= visibleLines - 1;
        firstLine -= (int)(GetMouseWheelMove() * 3.0f);
        if (firstLine < 0)
            firstLine = 0;
        if (firstLine > lastFirstLine)
            firstLine = lastFirstLine;
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        for (int i = 0; i < visibleLines && firstLine + i < licenseLineCount; i++)
            DrawTextEx(cyrillicFont, licenseLines[firstLine + i], (Vector2){10.0f, 10.0f + lineHeight * (float)i}, fontSize, 1.0f, DARKGRAY);
        if (GuiButton((Rectangle){(float)screenWidth / 2.0f - 20.0f, (float)height - 50.0f, 40.0f, 30.0f}, "ОК"))
            exitWindow = true;
        EndDrawing();
        ready = true;
    }
    if (height != windowHeight)
        SetWindowSize(screenWidth, windowHeight);
}

// The first thing in the loop of every screen: F1 shows the licenses.
static void license_Check(void)
{
    if (IsKeyPressed(KEY_F1))
        license_Show();
}

// The hint in the right bottom corner of the main screens.
static void license_Hint(void)
{
    const char *const text = "F1 - лицензии";
    const float fontSize = (float)cyrillicFont.baseSize + 1.0f;
    const Vector2 size = MeasureTextEx(cyrillicFont, text, fontSize, 1.0f);
    DrawTextEx(cyrillicFont, text, (Vector2){(float)screenWidth - size.x - 10.0f, (float)screenHeight - size.y - 6.0f}, fontSize, 1.0f, GRAY);
}

void gui_Init(void)
{
    InitWindow(screenWidth, screenHeight, "Решение задачи Эйнштейна на РефалАБ");
    SetExitKey(0);
    cyrillicFont = load_CyrillicFont();
    SetTargetFPS(60);
    GuiSetFont(cyrillicFont);
    sizeCyrillicFont = (float)cyrillicFont.baseSize + 1.0f;
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);
}

void gui_Close(void)
{
    UnloadFont(cyrillicFont);
    MemFree(licenseLines);
    MemFree(licenseText);
    CloseWindow();
}

bool dialog_Info(void)
{
    bool ok = false;
    bool exitWindow = false;
    while (!exitWindow)
    {
        license_Check();
        exitWindow = WindowShouldClose();
        const bool enter = IsKeyPressed(KEY_ENTER);
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        DrawTextEx(cyrillicFont, "Задача Эйнштейна.", (Vector2){10.0f, 20.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "Условия:", (Vector2){10.0f, 50.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "1. Есть 5 домов разных цветов.", (Vector2){10.0f, 80.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "2. В каждом доме живет по одному человеку, отличающегося от другого по национальности.", (Vector2){10.0f, 110.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "3. Каждый обитатель пьет только один определенный напиток, курит определенную марку сигарет и держит животное.", (Vector2){10.0f, 140.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "4. Никто из пяти людей не пьет одинакового напитка, не курит одинаковые сигареты и не держит одинаковых животных.", (Vector2){10.0f, 170.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "Вопрос: Чья рыба?", (Vector2){10.0f, 230.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "Подсказки:", (Vector2){10.0f, 290.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "1.  Англичанин живет в красном доме.", (Vector2){10.0f, 320.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "2.  У шведа есть собака.", (Vector2){10.0f, 350.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "3.  Датчанин пьет чай.", (Vector2){10.0f, 380.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "4.  Зеленый дом стоит слева от белого.", (Vector2){10.0f, 410.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "5.  Обитатель зеленого дома пьет кофе.", (Vector2){10.0f, 440.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "6.  Человек, который курит Pall Mall, держит птицу.", (Vector2){10.0f, 470.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "7.  Обитатель среднего дома пьет молоко.", (Vector2){10.0f, 500.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "8.  Обитатель желтого дома курит Dunhill.", (Vector2){10.0f, 530.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "9.  Норвежец живет в первом доме.", (Vector2){10.0f, 560.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "10. Курильщик Marlboro живет возле того, у кого есть кошка.", (Vector2){10.0f, 590.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "11. Человек, у которого есть конь, живет возле того, кто курит Dunhill.", (Vector2){10.0f, 620.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "12. Курильщик Winfield пьет пиво.", (Vector2){10.0f, 650.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "13. Норвежец живет возле голубого дома.", (Vector2){10.0f, 680.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "14. Немец курит Rothmans.", (Vector2){10.0f, 710.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "15. Курильщик Marlboro живет по соседству с человеком, который пьет воду.", (Vector2){10.0f, 740.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        if (GuiButton((Rectangle){screenWidth / 2 - 80, 770, 160, 30}, "Решить задачу") || enter)
        {
            ok = true;
            exitWindow = true;
        }
        license_Hint();
        EndDrawing();
    }
    return ok;
}

int view_Show(const char *answer, uint32_t steps, uint32_t steps_Back, uint32_t rule, const char *rule_Text, char table[6][6][32], uint32_t position)
{
    int result = 0;
    bool exitWindow = false;
    screenHeight = 550;
    SetWindowSize(screenWidth, screenHeight);
    while (!exitWindow)
    {
        license_Check();
        exitWindow = WindowShouldClose();
        const bool right = IsKeyPressed(KEY_RIGHT);
        const bool left = IsKeyPressed(KEY_LEFT);
        const bool up = IsKeyPressed(KEY_UP);
        const bool down = IsKeyPressed(KEY_DOWN);
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        DrawTextEx(cyrillicFont, "Вопрос: Чья рыба?", (Vector2){10.0f, 20.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, TextFormat("Ответ: %s имеет рыбу.", answer), (Vector2){10.0f, 60.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, TextFormat("Подсказка %u: %s", rule, rule_Text), (Vector2){10.0f, 140.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        for (size_t i = 0; i < 6; i++)
            for (size_t j = 0; j < 6; j++)
                DrawTextEx(cyrillicFont, table[i][j], (Vector2){10.0f + 210.0f * (float)j, 180.0f + 40.0f * (float)i}, sizeCyrillicFont, 1.0f, DARKGRAY);
        if (position > 0)
        {
            if (GuiButton((Rectangle){10, 420, 320, 30}, GuiIconText(ICON_PLAYER_PREVIOUS, NULL)) || up)
            {
                result = 1;
                exitWindow = true;
            };
            if (GuiButton((Rectangle){330, 420, 320, 30}, GuiIconText(ICON_PLAYER_PLAY_BACK, NULL)) || left)
            {
                result = 2;
                exitWindow = true;
            };
        }
        if (position < 2)
        {
            if (GuiButton((Rectangle){650, 420, 320, 30}, GuiIconText(ICON_PLAYER_PLAY, NULL)) || right)
            {
                result = 3;
                exitWindow = true;
            };
            if (GuiButton((Rectangle){970, 420, 320, 30}, GuiIconText(ICON_PLAYER_NEXT, NULL)) || down)
            {
                result = 4;
                exitWindow = true;
            };
        }
        DrawTextEx(cyrillicFont, TextFormat("Количество шагов без возвращения: %u.", steps), (Vector2){10.0f, 470.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, TextFormat("Количество шагов с возвращением: %u.", steps_Back), (Vector2){10.0f, 510.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        license_Hint();
        EndDrawing();
    }
    return result;
}

bool dialog_Is_Exit(void)
{
    bool isExit = true;
    bool exitWindow = false;
    while (!exitWindow)
    {
        license_Check();
        exitWindow = WindowShouldClose();
        const bool enter = IsKeyPressed(KEY_ENTER);
        const bool escape = IsKeyPressed(KEY_ESCAPE);
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(RAYWHITE, 0.8f));
        int result = GuiMessageBox((Rectangle){screenWidth / 2 - 180, (float)screenHeight / 2 - 50, 360, 100}, GuiIconText(ICON_EXIT, "Выход"), "Вы действительно хотите выйти?", "Да;Нет");
        if (result == 0 || result == 1 || result == 2 || enter || escape)
        {
            exitWindow = true;
            if (result == 0 || result == 2 || escape)
                isExit = false;
        }
        EndDrawing();
    }
    return isExit;
}
