// ======================================================
//  THE LAST DOOR - Escape Room Game
// ======================================================

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <cctype>
#include <optional>
#include <string>
#include <vector>
#include <sstream>
#include "Player.h"

using namespace std;

// ======================================================
// 1. THEME CONSTANTS
// ======================================================

const sf::Color GOLD(190, 150, 75);
const sf::Color GOLD_BRIGHT(222, 180, 98);
const sf::Color GOLD_LIGHT(240, 205, 135);
const sf::Color GOLD_DIM(150, 115, 65);
const sf::Color TEXT_MAIN(238, 229, 212);
const sf::Color TEXT_SOFT(200, 186, 162);
const sf::Color GOOD_COLOR(150, 205, 135);
const sf::Color BAD_COLOR(228, 130, 110);
const sf::Color HINT_COLOR(235, 205, 145);

const std::uint32_t STYLE_BOLD = sf::Text::Bold;
const std::uint32_t STYLE_ITALIC = sf::Text::Italic;

// ======================================================
// 2. TEXT, DRAWING AND LAYOUT HELPERS
// ======================================================

// Centres text on a point using its exact bounds (used by Button).
void centerText(sf::Text& text, float x, float y) {
    sf::FloatRect b = text.getLocalBounds();

    text.setOrigin({
        b.position.x + b.size.x / 2.f,
        b.position.y + b.size.y / 2.f
    });

    text.setPosition({x, y});
}

// Horizontally centred on cx; vertical position uses the font's line box,
// so every line sits on the same baseline whatever letters it contains.
void centerLine(sf::Text& t, float cx, float cy) {
    const float ls =
        t.getFont().getLineSpacing(t.getCharacterSize());

    sf::FloatRect b = t.getLocalBounds();

    t.setOrigin({b.position.x + b.size.x / 2.f, 0.f});
    t.setPosition({cx, cy - ls / 2.f});
}

vector<string> makeWrappedLines(sf::Text& measureText,
                                const string& content,
                                float maxWidth) {
    vector<string> lines;
    istringstream stream(content);
    string word;
    string line;

    while (stream >> word) {
        string candidate = line.empty() ? word : line + " " + word;
        measureText.setString(candidate);

        if (measureText.getLocalBounds().size.x > maxWidth &&
            !line.empty()) {
            lines.push_back(line);
            line = word;
        }
        else {
            line = candidate;
        }
    }

    if (!line.empty())
        lines.push_back(line);

    return lines;
}

// Number of lines a paragraph block will occupy (for vertical centring).
int countLines(const sf::Font& font, const string& content,
               unsigned int size, float maxWidth,
               std::uint32_t style = 0) {
    sf::Text measure(font, "", size);
    measure.setStyle(style);

    istringstream paragraphs(content);
    string para;
    int total = 0;

    while (getline(paragraphs, para)) {
        vector<string> lines =
            makeWrappedLines(measure, para, maxWidth);

        total += lines.empty() ? 1 : static_cast<int>(lines.size());
    }

    return total;
}

void drawLine(sf::RenderWindow& w, const sf::Font& font,
              const string& content, unsigned int size,
              sf::Color color, float cx, float cy,
              std::uint32_t style = 0, float spacing = 1.f) {
    sf::Text t(font, content, size);
    t.setFillColor(color);
    t.setStyle(style);
    t.setLetterSpacing(spacing);

    centerLine(t, cx, cy);
    w.draw(t);
}

void drawLeftLine(sf::RenderWindow& w, const sf::Font& font,
                  const string& content, unsigned int size,
                  sf::Color color, float x, float cy) {
    sf::Text t(font, content, size);
    t.setFillColor(color);

    const float ls = font.getLineSpacing(size);
    t.setPosition({x, cy - ls / 2.f});
    w.draw(t);
}

void drawRightLine(sf::RenderWindow& w, const sf::Font& font,
                   const string& content, unsigned int size,
                   sf::Color color, float rightX, float cy,
                   float spacing = 1.f) {
    sf::Text t(font, content, size);
    t.setFillColor(color);
    t.setLetterSpacing(spacing);

    sf::FloatRect b = t.getLocalBounds();
    const float ls = font.getLineSpacing(size);

    t.setOrigin({b.position.x + b.size.x, 0.f});
    t.setPosition({rightX, cy - ls / 2.f});
    w.draw(t);
}

// Wraps and centres a paragraph (explicit '\n' starts a new line).
// Returns the y position after the last line.
float drawParagraph(sf::RenderWindow& w, const sf::Font& font,
                    const string& content, unsigned int size,
                    sf::Color color, float cx, float cy,
                    float maxWidth, float spacing,
                    std::uint32_t style = 0) {
    sf::Text measure(font, "", size);
    measure.setStyle(style);

    istringstream paragraphs(content);
    string para;
    float y = cy;

    while (getline(paragraphs, para)) {
        vector<string> lines =
            makeWrappedLines(measure, para, maxWidth);

        if (lines.empty()) {
            y += spacing;
            continue;
        }

        for (const string& line : lines) {
            drawLine(w, font, line, size, color, cx, y, style);
            y += spacing;
        }
    }

    return y;
}

// Gothic title: soft drop shadow + faint golden glow + bright face.
void drawTitle(sf::RenderWindow& w, const sf::Font& font,
               const string& content, unsigned int size,
               float cx, float cy) {
    sf::Text t(font, content, size);
    t.setLetterSpacing(1.15f);

    t.setFillColor(sf::Color(0, 0, 0, 210));
    centerLine(t, cx + 2.f, cy + 3.f);
    w.draw(t);

    t.setFillColor(sf::Color(255, 190, 80, 34));

    const float off[4][2] = {{-1.5f, 0.f}, {1.5f, 0.f},
                             {0.f, -1.5f}, {0.f, 1.5f}};

    for (const auto& o : off) {
        centerLine(t, cx + o[0], cy + o[1]);
        w.draw(t);
    }

    t.setFillColor(GOLD_LIGHT);
    centerLine(t, cx, cy);
    w.draw(t);
}

string normalizeAnswer(string answer) {
    transform(
        answer.begin(),
        answer.end(),
        answer.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        }
    );

    size_t first = answer.find_first_not_of(" \t\n\r");
    size_t last = answer.find_last_not_of(" \t\n\r");

    if (first == string::npos)
        return "";

    return answer.substr(first, last - first + 1);
}

// Lower-cases, trims, and ignores a leading "a", "an" or "the".
string cleanAnswer(const string& raw) {
    string a = normalizeAnswer(raw);

    const string prefixes[3] = {"a ", "an ", "the "};

    for (const string& p : prefixes) {
        if (a.size() > p.size() && a.compare(0, p.size(), p) == 0) {
            a = a.substr(p.size());
            break;
        }
    }

    return a;
}

string formatTime(int seconds) {
    ostringstream out;

    if (seconds / 60 < 10)
        out << '0';

    out << seconds / 60 << ':';

    if (seconds % 60 < 10)
        out << '0';

    out << seconds % 60;

    return out.str();
}

// ======================================================
// 3. UI WIDGETS
// ======================================================

// Room HUD button (dark face, thin gold border).
struct Button {
    sf::RectangleShape shape;
    sf::Text label;

    Button(const sf::Font& font, const string& text,
           unsigned int size, sf::Vector2f position,
           sf::Vector2f dimensions)
        : shape(dimensions), label(font, text, size) {

        shape.setPosition(position);
        shape.setFillColor(sf::Color(42, 30, 29, 245));
        shape.setOutlineThickness(2.f);
        shape.setOutlineColor(sf::Color(190, 150, 75));

        label.setFillColor(sf::Color(240, 220, 180));
        centerText(
            label,
            position.x + dimensions.x / 2.f,
            position.y + dimensions.y / 2.f
        );
    }

    bool contains(sf::Vector2f point) const {
        return shape.getGlobalBounds().contains(point);
    }

    void draw(sf::RenderWindow& window) const {
        window.draw(shape);
        window.draw(label);
    }
};

// Gilded dialog button: dark face, double gold border, spaced caps.
// Lights up with a warm fill on hover.
struct GoldButton {
    sf::RectangleShape shape;
    sf::RectangleShape inner;
    sf::Text label;

    GoldButton(const sf::Font& font, const string& text,
               sf::Vector2f position,
               sf::Vector2f dimensions = {200.f, 46.f})
        : shape(dimensions),
          inner({dimensions.x - 10.f, dimensions.y - 10.f}),
          label(font, text, 15) {

        shape.setPosition(position);
        shape.setOutlineThickness(2.f);

        inner.setPosition({position.x + 5.f, position.y + 5.f});
        inner.setFillColor(sf::Color::Transparent);
        inner.setOutlineThickness(1.f);

        label.setStyle(sf::Text::Bold);
        label.setLetterSpacing(1.35f);

        centerLine(
            label,
            position.x + dimensions.x / 2.f,
            position.y + dimensions.y / 2.f
        );
    }

    bool contains(sf::Vector2f point) const {
        return shape.getGlobalBounds().contains(point);
    }

    void draw(sf::RenderWindow& window, sf::Vector2f mouse) {
        const bool hot = contains(mouse);

        shape.setFillColor(hot ? sf::Color(84, 60, 30)
                               : sf::Color(30, 22, 23));
        shape.setOutlineColor(hot ? sf::Color(255, 218, 125)
                                  : GOLD);
        inner.setOutlineColor(hot ? sf::Color(200, 160, 85)
                                  : sf::Color(98, 76, 44));
        label.setFillColor(hot ? sf::Color(255, 240, 200)
                               : GOLD_LIGHT);

        window.draw(shape);
        window.draw(inner);
        window.draw(label);
    }
};

// ======================================================
// 4. ORNATE DIALOG DRAWING HELPERS
// ======================================================

void fillRect(sf::RenderWindow& w, float x, float y,
              float width, float height, sf::Color color) {
    sf::RectangleShape r({width, height});
    r.setPosition({x, y});
    r.setFillColor(color);
    w.draw(r);
}

void drawDiamond(sf::RenderWindow& w, float cx, float cy,
                 float half, sf::Color color) {
    sf::RectangleShape d({half * 1.414f, half * 1.414f});
    d.setOrigin({half * 0.707f, half * 0.707f});
    d.setRotation(sf::degrees(45.f));
    d.setPosition({cx, cy});
    d.setFillColor(color);
    w.draw(d);
}

// Gilded frame: soft shadow, dark gradient face, double border,
// brass corner brackets and corner diamonds.
void drawFrame(sf::RenderWindow& w, float x, float y,
               float width, float height) {

    // soft shadow
    for (int i = 3; i >= 1; i--) {
        const float g = static_cast<float>(i) * 7.f;
        sf::RectangleShape s({width + g * 2.f, height + g * 2.f});
        s.setPosition({x - g, y - g});
        s.setFillColor(sf::Color(0, 0, 0, 38));
        w.draw(s);
    }

    // dark gradient face
    sf::VertexArray face(sf::PrimitiveType::TriangleStrip, 4);
    const sf::Color top(31, 23, 28, 252);
    const sf::Color bottom(12, 9, 12, 252);

    face[0].position = {x, y};
    face[1].position = {x + width, y};
    face[2].position = {x, y + height};
    face[3].position = {x + width, y + height};
    face[0].color = top;
    face[1].color = top;
    face[2].color = bottom;
    face[3].color = bottom;
    w.draw(face);

    // outer gold border
    sf::RectangleShape outer({width, height});
    outer.setPosition({x, y});
    outer.setFillColor(sf::Color::Transparent);
    outer.setOutlineThickness(3.f);
    outer.setOutlineColor(GOLD);
    w.draw(outer);

    // inner hairline border
    sf::RectangleShape inner({width - 24.f, height - 24.f});
    inner.setPosition({x + 12.f, y + 12.f});
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineThickness(1.f);
    inner.setOutlineColor(sf::Color(128, 98, 54));
    w.draw(inner);

    // brass corner brackets
    const float L = 38.f;
    const float T = 3.f;
    const float m = 12.f;
    const sf::Color brass(214, 172, 92);

    // top-left
    fillRect(w, x + m, y + m - 1.f, L, T, brass);
    fillRect(w, x + m - 1.f, y + m, T, L, brass);
    // top-right
    fillRect(w, x + width - m - L, y + m - 1.f, L, T, brass);
    fillRect(w, x + width - m - 2.f, y + m, T, L, brass);
    // bottom-left
    fillRect(w, x + m, y + height - m - 2.f, L, T, brass);
    fillRect(w, x + m - 1.f, y + height - m - L, T, L, brass);
    // bottom-right
    fillRect(w, x + width - m - L, y + height - m - 2.f, L, T, brass);
    fillRect(w, x + width - m - 2.f, y + height - m - L, T, L, brass);

    // corner diamonds
    drawDiamond(w, x, y, 6.f, GOLD_BRIGHT);
    drawDiamond(w, x + width, y, 6.f, GOLD_BRIGHT);
    drawDiamond(w, x, y + height, 6.f, GOLD_BRIGHT);
    drawDiamond(w, x + width, y + height, 6.f, GOLD_BRIGHT);
}

// Thin rule with a centred ornament.
void drawDivider(sf::RenderWindow& w, float cx, float y, float width) {
    const float gap = 26.f;

    fillRect(w, cx - width / 2.f, y - 0.5f,
             width / 2.f - gap, 1.5f, sf::Color(140, 108, 58));
    fillRect(w, cx + gap, y - 0.5f,
             width / 2.f - gap, 1.5f, sf::Color(140, 108, 58));

    drawDiamond(w, cx, y, 6.f, GOLD_BRIGHT);
    drawDiamond(w, cx - 16.f, y, 3.f, GOLD_DIM);
    drawDiamond(w, cx + 16.f, y, 3.f, GOLD_DIM);
}

// Centred answer field with a pulsing underline instead of a cramped
// blinking bar.
void drawInputBox(sf::RenderWindow& w, const sf::Font& font,
                  const string& value, const string& placeholder,
                  float cx, float top, float seconds) {
    const float width = 400.f;
    const float height = 46.f;
    const float left = cx - width / 2.f;

    sf::RectangleShape box({width, height});
    box.setPosition({left, top});
    box.setFillColor(sf::Color(8, 6, 8));
    box.setOutlineThickness(2.f);
    box.setOutlineColor(GOLD);
    w.draw(box);

    sf::RectangleShape inner({width - 10.f, height - 10.f});
    inner.setPosition({left + 5.f, top + 5.f});
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineThickness(1.f);
    inner.setOutlineColor(sf::Color(78, 60, 36));
    w.draw(inner);

    const float pulse = (sin(seconds * 3.2f) + 1.f) / 2.f;

    fillRect(w, left + 26.f, top + height - 9.f, width - 52.f, 1.5f,
             sf::Color(222, 180, 98,
                       static_cast<std::uint8_t>(70.f + 150.f * pulse)));

    if (value.empty()) {
        drawLine(w, font, placeholder, 16, sf::Color(122, 108, 88),
                 cx, top + height / 2.f - 2.f, STYLE_ITALIC);
        return;
    }

    sf::Text t(font, value, 21);
    t.setFillColor(TEXT_MAIN);
    centerLine(t, cx, top + height / 2.f - 2.f);
    w.draw(t);

    if (fmod(seconds, 1.0f) < 0.55f) {
        const float textWidth = t.getLocalBounds().size.x;
        float cursorX = cx + textWidth / 2.f + 4.f;

        for (size_t i = value.size(); i > 0 && value[i - 1] == ' '; i--)
            cursorX += font.getGlyph(U' ', 21, false).advance;

        fillRect(w, cursorX, top + 9.f, 2.f, height - 20.f, GOLD_LIGHT);
    }
}

// Soft radial gradient used for halos, mist and vignette-style glows.
sf::Image makeHalo(unsigned int width, unsigned int height,
                   sf::Color tint, float maxAlpha, float power) {
    sf::Image img({width, height}, sf::Color::Transparent);

    for (unsigned int y = 0; y < height; y++) {
        for (unsigned int x = 0; x < width; x++) {

            const float dx = (static_cast<float>(x) -
                              static_cast<float>(width) / 2.f) /
                             (static_cast<float>(width) / 2.f);
            const float dy = (static_cast<float>(y) -
                              static_cast<float>(height) / 2.f) /
                             (static_cast<float>(height) / 2.f);

            const float d = sqrt(dx * dx + dy * dy);

            if (d < 1.f) {
                const float a = maxAlpha * pow(1.f - d, power);

                img.setPixel(
                    {x, y},
                    sf::Color(tint.r, tint.g, tint.b,
                              static_cast<std::uint8_t>(a))
                );
            }
        }
    }

    return img;
}

// ======================================================
// 5. PUZZLE DATA (the four OOP pillars)
// ======================================================

struct PuzzleInfo {
    string title;
    string question;
    string answer;
    string itemName;
    string ordinal;
    string digit;
    string solvedText;
    string hints[2];
};

const PuzzleInfo puzzles[4] = {
    {
        "THE PRIVATE ACCOUNT",
        "A bank account keeps its balance private. Nobody can change "
        "it directly; every change must go through approved functions "
        "such as deposit() and withdraw().\n"
        "Which OOP pillar protects data and controls access to it?",
        "encapsulation",
        "Encapsulation Clue",
        "First",
        "0",
        "Solved! The balance stays hidden behind deposit() and "
        "withdraw(). That is Encapsulation.\n"
        "The first digit of the chest code is 0.",
        {
            "Think about keeping the account balance private and "
            "controlling access through functions.",
            "The key idea is data hiding with controlled access: "
            "Encapsulation."
        }
    },
    {
        "THE FAMILY TREE",
        "A class named Vehicle has a start() function. Car and Bike "
        "are child classes, and both can use start() without writing "
        "it again.\n"
        "Which OOP pillar makes this reuse possible?",
        "inheritance",
        "Inheritance Clue",
        "Second",
        "5",
        "Solved! Car and Bike receive start() from Vehicle. "
        "That is Inheritance.\n"
        "The second digit of the chest code is 5.",
        {
            "A child class receives features from a parent class.",
            "Vehicle is the parent; Car and Bike are child classes. "
            "This is Inheritance."
        }
    },
    {
        "THE SHAPE SHOW",
        "A function named draw() is shared by Circle, Square and "
        "Triangle, yet each shape draws itself differently when "
        "draw() is called.\n"
        "Which OOP pillar lets one call behave in many ways?",
        "polymorphism",
        "Polymorphism Clue",
        "Third",
        "1",
        "Solved! One draw() call, many different results. "
        "That is Polymorphism.\n"
        "The third digit of the chest code is 1.",
        {
            "One function call can produce different results for "
            "different object types.",
            "Circle, Square and Triangle each implement draw() "
            "differently: Polymorphism."
        }
    },
    {
        "THE INVISIBLE ENGINE",
        "You drive a car with a steering wheel, a brake and an "
        "accelerator, without knowing how the engine works inside.\n"
        "Which OOP pillar hides complex details and shows only what "
        "is necessary?",
        "abstraction",
        "Abstraction Clue",
        "Final",
        "4",
        "Solved! Only the essentials are shown; the engine stays "
        "hidden. That is Abstraction.\n"
        "The final digit of the chest code is 4.",
        {
            "You only use the pedals and wheel; the engine stays hidden. "
            "Which pillar shows only what is necessary?",
            "The key idea is hiding complexity and showing essentials: "
            "Abstraction."
        }
    }
};

enum class Screen {
    Title, Letter, Room, Inspect, Inventory,
    ChestCode, ChestRiddle, DoorRiddle,
    KeyPopup, Win
};

// ======================================================
// MAIN
// ======================================================

int main() {

    // ##############################################################
    //  REGION 1 : WINDOW AND VIEW
    // ##############################################################

    const string windowTitle = "The Last Door - Escape Room";

    sf::RenderWindow window(
        sf::VideoMode({1000, 650}),
        windowTitle
    );

    window.setFramerateLimit(60);

    // Fixed 1000x650 game view, letterboxed on resize / fullscreen so
    // mouse coordinates always match what is drawn.
    sf::View gameView(sf::FloatRect({0.f, 0.f}, {1000.f, 650.f}));

    auto updateViewport = [&](sf::Vector2u size) {
        if (size.x == 0 || size.y == 0)
            return;

        const float windowRatio =
            static_cast<float>(size.x) / static_cast<float>(size.y);
        const float viewRatio = 1000.f / 650.f;

        float w = 1.f, h = 1.f, x = 0.f, y = 0.f;

        if (windowRatio > viewRatio) {
            w = viewRatio / windowRatio;
            x = (1.f - w) / 2.f;
        }
        else {
            h = windowRatio / viewRatio;
            y = (1.f - h) / 2.f;
        }

        gameView.setViewport(sf::FloatRect({x, y}, {w, h}));
        window.setView(gameView);
    };

    updateViewport(window.getSize());

    bool fullscreen = false;

    // ##############################################################
    //  REGION 2 : ASSET LOADING
    // ##############################################################

    // ==================================================
    // FONTS
    // ==================================================

    sf::Font bodyFont;
    sf::Font headingFont;

    if (!headingFont.openFromFile("Asset/CinzelDecorative-Black.ttf"))
        return 1;

    if (!bodyFont.openFromFile("Asset/ARIAL.TTF"))
        return 1;

    // ==================================================
    // TITLE BACKGROUND
    // ==================================================

    sf::Texture titleTexture;

    if (!titleTexture.loadFromFile("Asset/background.png"))
        return 1;

    sf::Sprite titleBackground(titleTexture);

    titleBackground.setScale({
        1000.f / titleTexture.getSize().x,
        650.f / titleTexture.getSize().y
    });

    // ==================================================
    // CLICK SOUND
    // ==================================================

    sf::Music clickSound;

    const bool clickSoundLoaded =
        clickSound.openFromFile("Asset/click.mp3");

    if (clickSoundLoaded)
        clickSound.setVolume(70.f);

    auto playClickSound = [&]() {
        if (clickSoundLoaded) {
            clickSound.stop();
            clickSound.play();
        }
    };

    // ==================================================
    // ERROR BUZZER (synthesized, played when the hint limit is hit)
    // ==================================================

    sf::SoundBuffer buzzerBuffer;
    {
        const unsigned int sampleRate = 44100;
        const std::size_t sampleCount =
            static_cast<std::size_t>(sampleRate * 0.28);
        vector<std::int16_t> samples(sampleCount);

        for (std::size_t i = 0; i < sampleCount; i++) {
            const float t = static_cast<float>(i) / sampleRate;

            // harsh low square wave pair (slightly detuned) = buzzer
            const float a = sinf(2.f * 3.14159265f * 150.f * t) >= 0.f
                                ? 1.f : -1.f;
            const float b = sinf(2.f * 3.14159265f * 158.f * t) >= 0.f
                                ? 1.f : -1.f;

            // quick attack, fade out at the end
            const float fade = min(1.f, (0.28f - t) / 0.06f);
            const float attack = min(1.f, t / 0.005f);

            samples[i] = static_cast<std::int16_t>(
                9000.f * 0.5f * (a + b) * fade * attack);
        }

        if (!buzzerBuffer.loadFromSamples(
                samples.data(), samples.size(), 1, sampleRate,
                {sf::SoundChannel::Mono})) {
            // buzzer stays silent if the buffer cannot be built
        }
    }

    sf::Sound buzzerSound(buzzerBuffer);
    buzzerSound.setVolume(80.f);

    auto playBuzzerSound = [&]() {
        buzzerSound.stop();
        buzzerSound.play();
    };

    // ==================================================
    // GOLDEN GLOW (title-screen button highlight)
    // ==================================================

    sf::Image glowImage({300, 160}, sf::Color::Transparent);

    for (unsigned int y = 0; y < 160; y++) {
        for (unsigned int x = 0; x < 300; x++) {

            float dx = (static_cast<float>(x) - 150.f) / 150.f;
            float dy = (static_cast<float>(y) - 80.f) / 80.f;

            float distance = sqrt(dx * dx + dy * dy);

            if (distance < 1.f) {
                float intensity = 1.f - distance;
                intensity *= intensity;

                std::uint8_t alpha =
                    static_cast<std::uint8_t>(150.f * intensity);

                glowImage.setPixel(
                    {x, y},
                    sf::Color(255, 190, 80, alpha)
                );
            }
        }
    }

    sf::Texture glowTexture(glowImage);
    sf::Sprite glowSprite(glowTexture);

    glowSprite.setPosition({350.f, 327.f});

    sf::Clock glowClock;

    // ==================================================
    // ROOM BACKGROUND
    // ==================================================

    sf::Texture roomTexture;

    if (!roomTexture.loadFromFile("Asset/room.png"))
        return 1;

    sf::Sprite roomBackground(roomTexture);

    const float roomScaleX =
        1000.f / roomTexture.getSize().x;

    const float roomScaleY =
        650.f / roomTexture.getSize().y;

    roomBackground.setScale({roomScaleX, roomScaleY});

    // ==================================================
    // CLOSE-UP IMAGES
    // ==================================================

    sf::Texture clockCloseTexture;
    sf::Texture drawerCloseTexture;
    sf::Texture bookCloseTexture;

    if (!clockCloseTexture.loadFromFile("Asset/clock_close.jpg"))
        return 1;

    if (!drawerCloseTexture.loadFromFile("Asset/drawer_close.jpeg"))
        return 1;

    if (!bookCloseTexture.loadFromFile("Asset/book_close.jpeg"))
        return 1;

    // ##############################################################
    //  REGION 3 : DIALOG VISUAL EFFECTS (medallion, vignette, halos, dust)
    // ##############################################################

    // Round medallion that shows the inspected object.
    sf::CircleShape cameo(46.f, 64);

    cameo.setOrigin({46.f, 46.f});
    cameo.setPosition({500.f, 76.f});
    cameo.setFillColor(sf::Color(236, 226, 210));
    cameo.setOutlineThickness(3.f);
    cameo.setOutlineColor(GOLD_BRIGHT);

    sf::Sprite dialogGlow(glowTexture);

    {
        sf::FloatRect gb = dialogGlow.getLocalBounds();

        dialogGlow.setOrigin({
            gb.position.x + gb.size.x / 2.f,
            gb.position.y + gb.size.y / 2.f
        });
    }

    // ---------- haunted atmosphere (vignette, halos, mist, dust) ----------

    sf::Image vignetteImage({1000, 650}, sf::Color::Transparent);

    for (unsigned int y = 0; y < 650; y++) {
        for (unsigned int x = 0; x < 1000; x++) {

            const float nx = (static_cast<float>(x) - 500.f) / 500.f;
            const float ny = (static_cast<float>(y) - 325.f) / 325.f;

            float d = sqrt(nx * nx + ny * ny) / 1.25f;

            if (d > 1.f)
                d = 1.f;

            const float a = 205.f + 48.f * d * d;

            vignetteImage.setPixel(
                {x, y},
                sf::Color(0, 0, 0, static_cast<std::uint8_t>(a))
            );
        }
    }

    sf::Texture vignetteTexture(vignetteImage);
    sf::Sprite vignette(vignetteTexture);

    sf::Texture warmHaloTexture(makeHalo(
        400, 260, sf::Color(255, 175, 75), 135.f, 1.3f));
    sf::Texture coldHaloTexture(makeHalo(
        400, 260, sf::Color(110, 150, 205), 95.f, 1.1f));

    sf::Sprite warmHalo(warmHaloTexture);
    sf::Sprite coldHalo(coldHaloTexture);

    warmHalo.setOrigin({200.f, 130.f});
    coldHalo.setOrigin({200.f, 130.f});

    auto flickerAt = [](float t) {
        return 0.80f + 0.12f * sin(t * 7.3f) +
               0.08f * sin(t * 12.9f + 1.7f);
    };

    // Draws everything that sits behind a dialog panel.
    auto drawBackdrop = [&](float now, float px, float py,
                            float pw, float ph) {

        window.draw(vignette);

        sf::RenderStates add;
        add.blendMode = sf::BlendAdd;

        const float cx = px + pw / 2.f;
        const float cy = py + ph / 2.f;

        // drifting cold mist
        for (int k = 0; k < 2; k++) {

            const float drift =
                sin(now * 0.18f + static_cast<float>(k) * 2.4f) * 90.f;

            const float breathe =
                1.f + 0.05f * sin(now * 0.5f + static_cast<float>(k));

            coldHalo.setPosition({
                cx + drift,
                cy + (k == 0 ? -70.f : 70.f)
            });

            coldHalo.setScale({
                (pw / 0.55f) / 400.f * breathe,
                (ph / 0.55f) / 260.f * breathe
            });

            coldHalo.setColor(sf::Color(255, 255, 255, 120));
            window.draw(coldHalo, add);
        }

        // flickering candle-gold aura around the panel
        warmHalo.setPosition({cx, cy});
        warmHalo.setScale({(pw / 0.72f) / 400.f, (ph / 0.72f) / 260.f});

        warmHalo.setColor(sf::Color(
            255, 255, 255,
            static_cast<std::uint8_t>(
                255.f * min(1.f, flickerAt(now)))
        ));

        window.draw(warmHalo, add);

        // floating dust motes
        for (int i = 0; i < 22; i++) {

            const float fi = static_cast<float>(i);
            const float speed = 8.f + static_cast<float>((i * 7) % 14);

            const float y =
                670.f - fmod(now * speed + fi * 97.f, 700.f);

            const float x =
                fmod(fi * 173.f + 37.f, 1000.f) +
                18.f * sin(now * 0.6f + fi * 1.7f);

            const float a =
                45.f + 40.f * sin(now * 1.3f + fi * 3.4f);

            sf::CircleShape mote(1.f + static_cast<float>(i % 3) * 0.6f);
            mote.setPosition({x, y});
            mote.setFillColor(sf::Color(
                255, 226, 170, static_cast<std::uint8_t>(a)));

            window.draw(mote, add);
        }
    };

    // ##############################################################
    //  REGION 4 : GAME STATE, HUD AND DIALOG WIDGETS
    // ##############################################################

    // ==================================================
    // GAME STATE
    // ==================================================

    Screen screen = Screen::Title;

    string input;
    string feedback;
    sf::Color feedbackColor = HINT_COLOR;

    int inspecting = -1;       // 0-3 puzzles, 4 chest
    bool clues[4] = {false, false, false, false};
    bool chestOpen = false;

    int hintUses[4] = {0, 0, 0, 0};
    int chestHintUses = 0;
    int doorHintUses = 0;
    int hintPenalty = 0;
    int hintsRemaining = 2;   // max 2 hints per game
    int finalSeconds = 0;

    vector<string> collectedItems;

    Player player;

    // ==================================================
    // ROOM HUD
    // ==================================================

    sf::RectangleShape messagePanel({960.f, 88.f});

    messagePanel.setPosition({20.f, 542.f});
    messagePanel.setFillColor(sf::Color(20, 15, 18, 238));
    messagePanel.setOutlineThickness(2.f);
    messagePanel.setOutlineColor(sf::Color(150, 115, 65));

    sf::Text message(
        bodyFont,
        "Explore the room. Click objects to inspect them.",
        17
    );

    message.setFillColor(sf::Color::White);
    message.setPosition({35.f, 554.f});

    auto setMessage = [&](const string& content) {
        vector<string> lines =
            makeWrappedLines(message, content, 920.f);

        string joined;

        for (const string& line : lines) {
            if (!joined.empty())
                joined += "\n";

            joined += line;
        }

        message.setString(joined);
    };

    sf::Text heading(bodyFont, "THE LAST DOOR", 23);

    heading.setFillColor(sf::Color(240, 205, 135));
    heading.setPosition({22.f, 10.f});

    sf::Text scoreText(bodyFont, "SCORE: 0", 18);

    scoreText.setFillColor(sf::Color(240, 220, 180));
    scoreText.setPosition({690.f, 18.f});

    sf::Text timerText(bodyFont, "TIME: 00:00", 18);

    timerText.setFillColor(sf::Color(240, 220, 180));
    timerText.setPosition({830.f, 18.f});

    Button inventoryButton(
        bodyFont, "INVENTORY", 16,
        {815.f, 48.f}, {155.f, 38.f}
    );

    // hint counter: sits in the HUD row, left of INVENTORY
    Button hintCounterButton(
        bodyFont, "HINTS LEFT: 2 / 2", 16,
        {640.f, 48.f}, {165.f, 38.f}
    );

    // ==================================================
    // DIALOG BUTTONS
    // ==================================================

    // Inspection dialog
    GoldButton inspectHintButton(
        bodyFont, "GET A HINT (-5)", {282.f, 524.f});
    GoldButton inspectBackButton(
        bodyFont, "BACK TO ROOM", {518.f, 524.f});
    GoldButton inspectBackCenterButton(
        bodyFont, "BACK TO ROOM", {400.f, 524.f});
    GoldButton chestOpenCodeButton(
        bodyFont, "ENTER CODE", {282.f, 524.f});

    // Chest code dialog
    GoldButton codeConfirmButton(
        bodyFont, "CONFIRM", {282.f, 456.f});
    GoldButton codeCancelButton(
        bodyFont, "CANCEL", {518.f, 456.f});

    // Riddle dialogs (chest + door share one layout)
    GoldButton riddleHintButton(
        bodyFont, "GET A HINT (-5)", {282.f, 484.f});
    GoldButton riddleBackButton(
        bodyFont, "BACK TO ROOM", {518.f, 484.f});

    // Inventory, key popup, victory
    GoldButton inventoryCloseButton(
        bodyFont, "CLOSE", {400.f, 504.f});
    GoldButton keyContinueButton(
        bodyFont, "CONTINUE", {400.f, 470.f});
    GoldButton playAgainButton(
        bodyFont, "PLAY AGAIN", {280.f, 482.f});
    GoldButton exitButton(
        bodyFont, "EXIT", {520.f, 482.f});

    // Letter screen
    GoldButton letterContinueButton(
        bodyFont, "CONTINUE", {400.f, 522.f});

    // ==================================================
    // GOLDEN KEY ARTWORK
    // ==================================================

    sf::CircleShape keyHead(24.f);

    keyHead.setOrigin({24.f, 24.f});
    keyHead.setPosition({436.f, 262.f});
    keyHead.setFillColor(sf::Color::Transparent);
    keyHead.setOutlineThickness(8.f);
    keyHead.setOutlineColor(sf::Color(255, 205, 85));

    sf::RectangleShape keyShaft({136.f, 12.f});

    keyShaft.setOrigin({0.f, 6.f});
    keyShaft.setPosition({460.f, 262.f});
    keyShaft.setFillColor(sf::Color(255, 205, 85));

    sf::RectangleShape keyToothOne({12.f, 22.f});

    keyToothOne.setPosition({560.f, 262.f});
    keyToothOne.setFillColor(sf::Color(255, 205, 85));

    sf::RectangleShape keyToothTwo({12.f, 17.f});

    keyToothTwo.setPosition({582.f, 262.f});
    keyToothTwo.setFillColor(sf::Color(255, 205, 85));

    // ==================================================
    // ROOM CLICK AREAS
    // ==================================================

    const sf::Vector2f clockDialCenter(218.8f, 205.0f);

    const float clockDialRadiusX = 21.f;
    const float clockDialRadiusY = 20.f;

    const sf::FloatRect paintingArea(
        {317.f, 130.f}, {200.f, 153.f}
    );

    const sf::FloatRect chestArea(
        {728.f, 345.f}, {148.f, 143.f}
    );

    const sf::FloatRect mainDoorArea(
        {0.f, 65.f}, {105.f, 455.f}
    );

    const sf::FloatRect drawerArea(
        {384.f, 330.f}, {85.f, 39.f}
    );

    const sf::FloatRect bookshelfBookArea(
        {595.f, 160.f}, {18.f, 35.f}
    );

    auto clockDialContains = [&](sf::Vector2f point) {
        const float dx =
            (point.x - clockDialCenter.x) / clockDialRadiusX;

        const float dy =
            (point.y - clockDialCenter.y) / clockDialRadiusY;

        return dx * dx + dy * dy <= 1.f;
    };

    // ##############################################################
    //  REGION 5 : GAME LOGIC
    // ##############################################################

    // ==================================================
    // GAME LOGIC HELPERS
    // ==================================================

    auto cluesFound = [&]() {
        int count = 0;

        for (bool c : clues)
            if (c)
                count++;

        return count;
    };

    auto allCluesFound = [&]() {
        return cluesFound() == 4;
    };

    auto setFeedback = [&](const string& text, sf::Color color) {
        feedback = text;
        feedbackColor = color;
    };

    auto goTo = [&](Screen next) {
        screen = next;
        input.clear();
        feedback.clear();
    };

    auto setInspection = [&](int object, const sf::FloatRect& area) {

        inspecting = object;

        const sf::Texture* tex = &roomTexture;

        if (object == 0)
            tex = &clockCloseTexture;
        else if (object == 2)
            tex = &drawerCloseTexture;
        else if (object == 3)
            tex = &bookCloseTexture;

        sf::IntRect rect({0, 0}, sf::Vector2i(tex->getSize()));

        if (object == 1 || object == 4) {
            rect = sf::IntRect(
                {
                    static_cast<int>(area.position.x / roomScaleX),
                    static_cast<int>(area.position.y / roomScaleY)
                },
                {
                    static_cast<int>(area.size.x / roomScaleX),
                    static_cast<int>(area.size.y / roomScaleY)
                }
            );
        }

        // centred square crop for the round medallion
        const int side = min(rect.size.x, rect.size.y);

        rect.position.x += (rect.size.x - side) / 2;
        rect.position.y += (rect.size.y - side) / 2;
        rect.size = {side, side};

        cameo.setTexture(tex);
        cameo.setTextureRect(rect);

        goTo(Screen::Inspect);
    };

    auto collectClue = [&](int index) {

        if (clues[index])
            return;

        const PuzzleInfo& p = puzzles[index];

        clues[index] = true;

        player.collectItem(p.itemName, "Clue");
        player.solvePuzzle();

        collectedItems.push_back(p.itemName);

        if (allCluesFound()) {
            setMessage(
                "FOUR OOP PILLARS UNLOCKED! "
                "Return to the chest and use the digits you found."
            );
        }
        else {
            string upper = p.answer;

            transform(
                upper.begin(), upper.end(), upper.begin(),
                [](unsigned char c) {
                    return static_cast<char>(toupper(c));
                }
            );

            setMessage(
                upper + " solved! " + p.ordinal + " digit: " +
                p.digit + ". (+10 points)"
            );
        }
    };

    auto resetGame = [&]() {

        goTo(Screen::Room);

        inspecting = -1;
        chestOpen = false;

        for (int i = 0; i < 4; i++) {
            clues[i] = false;
            hintUses[i] = 0;
        }

        chestHintUses = 0;
        doorHintUses = 0;
        hintPenalty = 0;
        hintsRemaining = 2;
        finalSeconds = 0;

        collectedItems.clear();

        player = Player{};
        player.startTimer();

        setMessage("Explore the room. Click objects to inspect them.");
    };

    // ---------- submit handlers ----------

    auto submitPuzzle = [&]() {

        if (inspecting < 0 || inspecting > 3 ||
            clues[inspecting] || input.empty())
            return;

        if (cleanAnswer(input) == puzzles[inspecting].answer) {
            collectClue(inspecting);
            input.clear();
            setFeedback("Correct! You earned 10 points.", GOOD_COLOR);
        }
        else {
            input.clear();
            setFeedback("Not quite! Give it another thought.", BAD_COLOR);
        }
    };

    auto submitChestCode = [&]() {

        if (input.empty())
            return;

        if (input == "0514" && allCluesFound()) {

            goTo(Screen::ChestRiddle);

            setMessage(
                "Correct code! But the chest has one final question..."
            );
        }
        else {
            input.clear();

            setFeedback(
                "Incorrect code. The lock does not budge.",
                BAD_COLOR
            );
        }
    };

    auto submitChestRiddle = [&]() {

        if (input.empty())
            return;

        if (cleanAnswer(input) == "constructor" && !chestOpen) {

            chestOpen = true;

            player.collectItem("Main Door Key", "Key");
            collectedItems.push_back("Main Door Key");
            player.solvePuzzle();

            setMessage(
                "BRILLIANT! The Constructor accepts your answer. "
                "You found the Main Door Key!"
            );

            goTo(Screen::KeyPopup);
        }
        else {
            input.clear();

            setFeedback(
                "Incorrect. The secret remains hidden. Try again.",
                BAD_COLOR
            );
        }
    };

    auto submitDoorRiddle = [&]() {

        if (input.empty())
            return;

        if (cleanAnswer(input) == "keyboard" &&
            chestOpen && player.hasItem("Main Door Key")) {

            finalSeconds = player.getElapsedSeconds();
            goTo(Screen::Win);
        }
        else {
            input.clear();

            setFeedback(
                "Not quite! Give it another thought.",
                BAD_COLOR
            );
        }
    };

    auto giveHint = [&](int& uses, const string hintList[2],
                        const string& prefix) {

        if (hintsRemaining <= 0) {
            playBuzzerSound();
            setFeedback(
                "Error: the hint limit is finished. "
                "You have used all 2 hints.",
                BAD_COLOR
            );
        }
        else if (uses < 2) {
            setFeedback(
                prefix + " " + to_string(uses + 1) + ": " +
                hintList[uses],
                HINT_COLOR
            );

            uses++;
            hintsRemaining--;
            hintPenalty += 5;
        }
        else {
            setFeedback(
                "No more hints are available here.",
                TEXT_SOFT
            );
        }
    };

    const string chestHints[2] = {
        "It is a special function that shares its name with its class.",
        "It runs automatically the moment an object is created."
    };

    const string doorHints[2] = {
        "Think of a device you use to type.",
        "It has letters, numbers, a space bar and an Enter key."
    };

    auto goBackToRoom = [&]() {
        inspecting = -1;
        goTo(Screen::Room);
    };

    auto isTextScreen = [&]() {
        return screen == Screen::ChestCode ||
               screen == Screen::ChestRiddle ||
               screen == Screen::DoorRiddle ||
               (screen == Screen::Inspect &&
                inspecting >= 0 && inspecting <= 3 &&
                !clues[inspecting]);
    };

    // ##############################################################
    //  REGION 6 : EVENT HANDLING
    // ##############################################################

    // Window-level keys (F11), navigation (ESC), text editing and submit.
    auto handleKeyPressed = [&](const sf::Event::KeyPressed* key) {

        if (key->code == sf::Keyboard::Key::F11) {

            fullscreen = !fullscreen;

            if (fullscreen) {
                window.create(
                    sf::VideoMode::getDesktopMode(),
                    windowTitle,
                    sf::State::Fullscreen
                );
            }
            else {
                window.create(
                    sf::VideoMode({1000, 650}),
                    windowTitle
                );
            }

            window.setFramerateLimit(60);
            updateViewport(window.getSize());
            return;
        }

        if (key->code == sf::Keyboard::Key::Escape) {

            switch (screen) {
                case Screen::Room:
                    screen = Screen::Title;
                    break;
                case Screen::Inspect:
                case Screen::Inventory:
                case Screen::ChestRiddle:
                case Screen::DoorRiddle:
                    goBackToRoom();
                    break;
                case Screen::ChestCode:
                    goTo(Screen::Inspect);
                    break;
                case Screen::KeyPopup:
                    goTo(Screen::Room);
                    break;
                default:
                    break;
            }
        }

        if (key->code == sf::Keyboard::Key::Backspace &&
            isTextScreen() && !input.empty())
            input.pop_back();

        if (key->code == sf::Keyboard::Key::Enter) {

            if (screen == Screen::Inspect)
                submitPuzzle();
            else if (screen == Screen::ChestCode)
                submitChestCode();
            else if (screen == Screen::ChestRiddle)
                submitChestRiddle();
            else if (screen == Screen::DoorRiddle)
                submitDoorRiddle();
        }
    };

    // Characters typed into the active answer field.
    auto handleTextEntered = [&](const sf::Event::TextEntered* typed) {

        if (!isTextScreen())
            return;

        const char32_t c = typed->unicode;

        if (screen == Screen::ChestCode) {

            if (c >= '0' && c <= '9' && input.size() < 4)
                input += static_cast<char>(c);
        }
        else if (((c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') ||
                  c == ' ') &&
                 input.size() < 30) {

            input += static_cast<char>(c);
        }
    };

    // Left-click handling for every screen.
    auto handleMouseClick = [&](const sf::Event::MouseButtonPressed* mouse) {

        if (mouse->button != sf::Mouse::Button::Left)
            return;

        const sf::Vector2f pos =
            window.mapPixelToCoords(mouse->position);

        switch (screen) {

        // ---------- title ----------
        case Screen::Title:

            if (pos.x >= 390.f && pos.x <= 610.f &&
                pos.y >= 370.f && pos.y <= 445.f) {

                playClickSound();
                goTo(Screen::Letter);
            }

            break;

        // ---------- letter ----------
        case Screen::Letter:

            if (letterContinueButton.contains(pos)) {
                playClickSound();
                resetGame();
            }

            break;

        // ---------- victory ----------
        case Screen::Win:

            if (playAgainButton.contains(pos)) {
                playClickSound();
                resetGame();
            }
            else if (exitButton.contains(pos)) {
                window.close();
            }

            break;

        // ---------- key popup ----------
        case Screen::KeyPopup:

            if (keyContinueButton.contains(pos)) {
                playClickSound();
                setMessage(
                    "You hold the Main Door Key. "
                    "Face the Main Door!"
                );
                goTo(Screen::Room);
            }

            break;

        // ---------- main door riddle ----------
        case Screen::DoorRiddle:

            if (riddleHintButton.contains(pos)) {
                playClickSound();
                giveHint(doorHintUses, doorHints, "HINT");
            }
            else if (riddleBackButton.contains(pos)) {
                playClickSound();
                goBackToRoom();
            }

            break;

        // ---------- chest riddle ----------
        case Screen::ChestRiddle:

            if (riddleHintButton.contains(pos)) {
                playClickSound();
                giveHint(chestHintUses, chestHints, "HINT");
            }
            else if (riddleBackButton.contains(pos)) {
                playClickSound();
                goBackToRoom();
            }

            break;

        // ---------- chest code ----------
        case Screen::ChestCode:

            if (codeConfirmButton.contains(pos)) {
                playClickSound();
                submitChestCode();
            }
            else if (codeCancelButton.contains(pos)) {
                playClickSound();
                goTo(Screen::Inspect);
            }

            break;

        // ---------- inventory ----------
        case Screen::Inventory:

            if (inventoryCloseButton.contains(pos)) {
                playClickSound();
                goTo(Screen::Room);
            }

            break;

        // ---------- object inspection ----------
        case Screen::Inspect:

            if (inspecting == 4) {

                if (!chestOpen && allCluesFound()) {

                    if (chestOpenCodeButton.contains(pos)) {
                        playClickSound();
                        goTo(Screen::ChestCode);
                    }
                    else if (inspectBackButton.contains(pos)) {
                        playClickSound();
                        goBackToRoom();
                    }
                }
                else if (inspectBackCenterButton.contains(pos)) {
                    playClickSound();
                    goBackToRoom();
                }
            }
            else if (clues[inspecting]) {

                if (inspectBackCenterButton.contains(pos)) {
                    playClickSound();
                    goBackToRoom();
                }
            }
            else {

                if (inspectHintButton.contains(pos)) {
                    playClickSound();
                    giveHint(
                        hintUses[inspecting],
                        puzzles[inspecting].hints,
                        "HINT"
                    );
                }
                else if (inspectBackButton.contains(pos)) {
                    playClickSound();
                    goBackToRoom();
                }
            }

            break;

        // ---------- room ----------
        case Screen::Room:

            if (inventoryButton.contains(pos)) {

                goTo(Screen::Inventory);
            }

            else if (mainDoorArea.contains(pos)) {

                playClickSound();

                if (chestOpen &&
                    player.hasItem("Main Door Key")) {

                    doorHintUses = 0;
                    goTo(Screen::DoorRiddle);
                }
                else {
                    setMessage(
                        "The Main Door is locked. "
                        "You need its key."
                    );
                }
            }

            else if (chestArea.contains(pos)) {

                playClickSound();

                setInspection(
                    4,
                    sf::FloatRect(
                        {720.f, 335.f},
                        {165.f, 160.f}
                    )
                );
            }

            else if (drawerArea.contains(pos)) {

                playClickSound();

                setInspection(
                    2,
                    sf::FloatRect(
                        {384.f, 330.f},
                        {85.f, 39.f}
                    )
                );
            }

            else if (paintingArea.contains(pos)) {

                playClickSound();

                setInspection(
                    1,
                    sf::FloatRect(
                        {315.f, 125.f},
                        {210.f, 165.f}
                    )
                );
            }

            else if (bookshelfBookArea.contains(pos)) {

                playClickSound();

                setInspection(
                    3,
                    sf::FloatRect(
                        {595.f, 160.f},
                        {18.f, 35.f}
                    )
                );
            }

            else if (clockDialContains(pos)) {

                playClickSound();

                setInspection(
                    0,
                    sf::FloatRect(
                        {198.f, 185.f},
                        {42.f, 40.f}
                    )
                );
            }

            else {
                setMessage("There is nothing useful here.");
            }

            break;
        }
    };

    // ##############################################################
    //  REGION 7 : RENDERING
    // ##############################################################

    // Feedback line (hint / correct / wrong) shared by all dialogs.
    auto drawFeedbackAt = [&](float cy, float width) {
        if (!feedback.empty())
            drawParagraph(window, bodyFont, feedback, 16,
                          feedbackColor, 500.f, cy, width, 22.f);
    };

    // Additive blending for glows.
    sf::RenderStates addBlend;
    addBlend.blendMode = sf::BlendAdd;

    // ---------- title screen ----------
    auto drawTitleScreen = [&](float now, sf::Vector2f mouse) {

        window.draw(titleBackground);

        bool hoveringPlay =
            mouse.x >= 390.f && mouse.x <= 610.f &&
            mouse.y >= 370.f && mouse.y <= 445.f;

        if (hoveringPlay) {

            float pulse =
                (sin(now * 4.f) + 1.f) / 2.f;

            std::uint8_t alpha =
                static_cast<std::uint8_t>(
                    100.f + 100.f * pulse
                );

            glowSprite.setColor(
                sf::Color(255, 255, 255, alpha)
            );

            window.draw(glowSprite);
        }
    };

    // ---------- vintage letter screen ----------
    auto drawLetterScreen = [&](float /*now*/, sf::Vector2f mouse) {

        window.draw(roomBackground);

        sf::RectangleShape shade({1000.f, 650.f});
        shade.setFillColor(sf::Color(8, 5, 6, 215));
        window.draw(shade);

        // parchment sheet
        sf::RectangleShape paper({600.f, 540.f});
        paper.setPosition({200.f, 48.f});
        paper.setFillColor(sf::Color(225, 203, 158));
        paper.setOutlineThickness(4.f);
        paper.setOutlineColor(sf::Color(110, 76, 40));
        window.draw(paper);

        sf::RectangleShape edge({576.f, 516.f});
        edge.setPosition({212.f, 60.f});
        edge.setFillColor(sf::Color::Transparent);
        edge.setOutlineThickness(2.f);
        edge.setOutlineColor(sf::Color(150, 110, 62));
        window.draw(edge);

        const sf::Color ink(70, 44, 24);
        const sf::Color inkSoft(105, 72, 42);

        drawLine(window, headingFont, "A LETTER FOR YOU", 30,
                 sf::Color(100, 60, 28), 500.f, 112.f);
        drawDivider(window, 500.f, 142.f, 380.f);

        drawLine(window, bodyFont, "Dear Traveller,", 20,
                 ink, 500.f, 184.f, STYLE_ITALIC);

        drawParagraph(
            window, bodyFont,
            "You are locked inside this room, and only your wits "
            "can free you.\n"
            "Solve the 4 puzzles hidden around the room. "
            "Each one rewards you with 1 digit.\n"
            "Use those 4 digits to unlock the treasure chest.\n"
            "Then take the key from the chest and use it "
            "to unlock the main door.",
            18, ink, 500.f, 226.f, 470.f, 26.f, STYLE_ITALIC
        );

        drawLine(window, bodyFont, "Good luck,", 19,
                 inkSoft, 500.f, 466.f, STYLE_ITALIC);
        drawLine(window, bodyFont, "- The Keeper of the Last Door", 17,
                 inkSoft, 500.f, 494.f, STYLE_ITALIC);

        letterContinueButton.draw(window, mouse);
    };

    // ---------- room and HUD (always drawn under dialogs) ----------
    auto drawRoom = [&]() {

        window.draw(roomBackground);
        window.draw(heading);
        window.draw(scoreText);
        window.draw(timerText);

        inventoryButton.draw(window);

        // hint counter only on the plain room view, never over popups
        if (screen == Screen::Room) {
            hintCounterButton.label.setString(
                "HINTS LEFT: " + to_string(hintsRemaining) + " / 2");
            hintCounterButton.label.setFillColor(
                hintsRemaining > 0 ? sf::Color(240, 220, 180)
                                   : BAD_COLOR);
            centerText(hintCounterButton.label,
                       hintCounterButton.shape.getPosition().x +
                           hintCounterButton.shape.getSize().x / 2.f,
                       hintCounterButton.shape.getPosition().y +
                           hintCounterButton.shape.getSize().y / 2.f);
            hintCounterButton.draw(window);
        }

        window.draw(messagePanel);
        window.draw(message);
    };

    // ---------- object inspection dialog (puzzles + chest) ----------
    auto drawInspectDialog = [&](float now, sf::Vector2f mouse) {

        const float flick = flickerAt(now);

        const bool isChest = (inspecting == 4);
        const bool solved = !isChest && clues[inspecting];

        string title, subtitle, body;

        if (isChest) {

            title = "THE TREASURE CHEST";
            subtitle = "CLUES FOUND:  " +
                       to_string(cluesFound()) + " / 4";

            if (chestOpen) {
                body =
                    "The chest stands open and the Main Door Key "
                    "is yours.\n"
                    "Return to the room and face the Main Door.";
            }
            else if (allCluesFound()) {
                body =
                    "All four OOP pillars are uncovered.\n"
                    "The four-dial lock is ready. Combine your "
                    "digits to open the chest.";
            }
            else {
                body =
                    "A heavy chest with a four-dial lock. It will "
                    "not budge until you have uncovered all four "
                    "OOP pillars.\n"
                    "Investigate the other objects in the room.";
            }
        }
        else {

            const PuzzleInfo& p = puzzles[inspecting];

            title = p.title;
            subtitle = "CLUE " + to_string(inspecting + 1) +
                       " OF 4" + (solved ? "   -   SOLVED" : "");
            body = solved ? p.solvedText : p.question;
        }

        const float px = 180.f, py = 76.f, pw = 640.f, ph = 544.f;

        drawBackdrop(now, px, py, pw, ph);
        drawFrame(window, px, py, pw, ph);

        // medallion: aura, backing disc, rings, image
        dialogGlow.setPosition({500.f, 76.f});
        dialogGlow.setScale({0.95f, 0.95f});
        dialogGlow.setColor(sf::Color(
            255, 255, 255,
            static_cast<std::uint8_t>(255.f * min(1.f, flick))));
        window.draw(dialogGlow, addBlend);

        sf::CircleShape backing(57.f, 64);
        backing.setOrigin({57.f, 57.f});
        backing.setPosition({500.f, 76.f});
        backing.setFillColor(sf::Color(14, 10, 13));
        backing.setOutlineThickness(3.f);
        backing.setOutlineColor(GOLD);
        window.draw(backing);

        sf::CircleShape outerRing(65.f, 64);
        outerRing.setOrigin({65.f, 65.f});
        outerRing.setPosition({500.f, 76.f});
        outerRing.setFillColor(sf::Color::Transparent);
        outerRing.setOutlineThickness(1.f);
        outerRing.setOutlineColor(GOLD_DIM);
        window.draw(outerRing);

        window.draw(cameo);

        // gentle brightening so dark close-ups stay readable
        cameo.setFillColor(sf::Color(62, 56, 50));
        cameo.setOutlineColor(sf::Color::Transparent);
        window.draw(cameo, addBlend);
        cameo.setFillColor(sf::Color(236, 226, 210));
        cameo.setOutlineColor(GOLD_BRIGHT);

        drawTitle(window, headingFont, title, 27, 500.f, 164.f);
        drawDivider(window, 500.f, 196.f, 440.f);

        drawLine(window, bodyFont, subtitle, 13,
                 sf::Color(176, 142, 82), 500.f, 220.f,
                 STYLE_BOLD, 3.f);

        const int n = countLines(bodyFont, body, 17, 540.f);
        const float bodyCenter = isChest ? 296.f : 308.f;

        drawParagraph(window, bodyFont, body, 17, TEXT_MAIN,
                      500.f,
                      bodyCenter - static_cast<float>(n - 1) * 13.f,
                      540.f, 26.f);

        if (isChest) {

            for (int i = 0; i < 4; i++) {

                const float slotX =
                    215.f + static_cast<float>(i) * 146.f;

                sf::RectangleShape slot({132.f, 44.f});
                slot.setPosition({slotX, 392.f});
                slot.setFillColor(
                    clues[i] ? sf::Color(56, 42, 28)
                             : sf::Color(22, 17, 19)
                );
                slot.setOutlineThickness(2.f);
                slot.setOutlineColor(
                    clues[i] ? GOLD : sf::Color(80, 64, 44)
                );
                window.draw(slot);

                string name = "LOCKED";

                if (clues[i]) {
                    name = puzzles[i].answer;

                    transform(
                        name.begin(), name.end(), name.begin(),
                        [](unsigned char c) {
                            return static_cast<char>(toupper(c));
                        }
                    );
                }

                drawLine(window, bodyFont, name, 12,
                         clues[i] ? GOLD_LIGHT
                                  : sf::Color(110, 96, 78),
                         slotX + 66.f, 414.f, STYLE_BOLD, 1.3f);
            }
        }

        if (!isChest && !solved) {

            drawInputBox(
                window, bodyFont, input,
                "Type your answer and press ENTER",
                500.f, 400.f, now
            );
        }

        drawFeedbackAt(470.f, 540.f);

        if (isChest) {

            if (!chestOpen && allCluesFound()) {
                chestOpenCodeButton.draw(window, mouse);
                inspectBackButton.draw(window, mouse);
            }
            else {
                inspectBackCenterButton.draw(window, mouse);
            }
        }
        else if (solved) {
            inspectBackCenterButton.draw(window, mouse);
        }
        else {
            inspectHintButton.draw(window, mouse);
            inspectBackButton.draw(window, mouse);
        }
    };

    // ---------- inventory dialog ----------
    auto drawInventoryDialog = [&](float now, sf::Vector2f mouse) {

        drawBackdrop(now, 240.f, 64.f, 520.f, 528.f);
        drawFrame(window, 240.f, 64.f, 520.f, 528.f);

        drawTitle(window, headingFont, "INVENTORY", 28, 500.f, 122.f);
        drawDivider(window, 500.f, 154.f, 380.f);

        if (collectedItems.empty()) {

            drawParagraph(
                window, bodyFont,
                "Your inventory is empty.\n"
                "Investigate the room to find clues.",
                18, TEXT_SOFT, 500.f, 292.f, 400.f, 30.f,
                STYLE_ITALIC
            );
        }
        else {

            for (size_t i = 0; i < collectedItems.size(); i++) {

                const float rowY =
                    190.f + static_cast<float>(i) * 50.f;

                const bool isKey =
                    (collectedItems[i] == "Main Door Key");

                sf::RectangleShape row({430.f, 40.f});
                row.setPosition({285.f, rowY});
                row.setFillColor(sf::Color(30, 23, 25));
                row.setOutlineThickness(1.f);
                row.setOutlineColor(sf::Color(110, 85, 45));
                window.draw(row);

                drawDiamond(window, 312.f, rowY + 20.f, 6.f,
                            isKey ? sf::Color(255, 215, 95)
                                  : GOLD);

                drawLeftLine(window, bodyFont, collectedItems[i],
                             17, TEXT_MAIN, 338.f, rowY + 20.f);

                drawRightLine(window, bodyFont,
                              isKey ? "KEY" : "CLUE",
                              12, GOLD, 698.f, rowY + 20.f, 2.f);
            }
        }

        drawLine(
            window, bodyFont,
            "Clues found: " + to_string(cluesFound()) +
            " / 4     |     Main Door Key: " +
            string(chestOpen ? "Yes" : "No"),
            15, TEXT_SOFT, 500.f, 458.f
        );

        inventoryCloseButton.draw(window, mouse);
    };

    // ---------- chest code dialog ----------
    auto drawChestCodeDialog = [&](float now, sf::Vector2f mouse) {

        drawBackdrop(now, 200.f, 95.f, 600.f, 460.f);
        drawFrame(window, 200.f, 95.f, 600.f, 460.f);

        drawTitle(window, headingFont, "THE CHEST CODE", 28,
                  500.f, 158.f);
        drawDivider(window, 500.f, 188.f, 400.f);

        drawParagraph(
            window, bodyFont,
            "The lock has four dials.\n"
            "Enter the four digits you discovered.",
            17, TEXT_MAIN, 500.f, 230.f, 460.f, 28.f
        );

        const float pulse = (sin(now * 3.2f) + 1.f) / 2.f;

        for (int i = 0; i < 4; i++) {

            const float boxX = 335.f + static_cast<float>(i) * 88.f;
            const bool active =
                (static_cast<size_t>(i) == input.size());

            sf::RectangleShape box({66.f, 84.f});
            box.setPosition({boxX, 292.f});
            box.setFillColor(sf::Color(8, 6, 8));
            box.setOutlineThickness(2.f);
            box.setOutlineColor(active ? GOLD_LIGHT : GOLD_DIM);
            window.draw(box);

            if (active) {
                fillRect(window, boxX + 14.f, 292.f + 84.f - 15.f,
                         38.f, 2.f,
                         sf::Color(222, 180, 98,
                             static_cast<std::uint8_t>(
                                 80.f + 170.f * pulse)));
            }

            if (static_cast<size_t>(i) < input.size()) {

                drawLine(window, bodyFont,
                         string(1, input[static_cast<size_t>(i)]),
                         40, TEXT_MAIN, boxX + 33.f, 334.f,
                         STYLE_BOLD);
            }
        }

        drawFeedbackAt(408.f, 480.f);

        codeConfirmButton.draw(window, mouse);
        codeCancelButton.draw(window, mouse);
    };

    // ---------- riddle dialogs (chest + main door share one layout) ----------
    auto drawRiddleDialog = [&](float now, sf::Vector2f mouse) {

        const bool chest = (screen == Screen::ChestRiddle);

        drawBackdrop(now, 190.f, 66.f, 620.f, 514.f);
        drawFrame(window, 190.f, 66.f, 620.f, 514.f);

        drawTitle(window, headingFont,
                  chest ? "THE CHEST'S FINAL RIDDLE"
                        : "THE FINAL CHALLENGE",
                  26, 500.f, 128.f);
        drawDivider(window, 500.f, 160.f, 440.f);

        drawLine(window, bodyFont,
                 chest ? "A VOICE WHISPERS FROM WITHIN"
                       : "THE LAST DOOR AWAITS YOUR ANSWER",
                 13, sf::Color(176, 142, 82), 500.f, 186.f,
                 STYLE_BOLD, 3.f);

        const string riddle = chest ?
            "I am called when an object is created.\n"
            "My name matches my class, and I set things up.\n"
            "What am I?"
        :
            "I have keys but no locks,\n"
            "I have space but no room,\n"
            "You can enter, but cannot walk inside.\n"
            "What am I?";

        const int n =
            countLines(bodyFont, riddle, 19, 520.f, STYLE_ITALIC);

        drawParagraph(
            window, bodyFont, riddle, 19,
            sf::Color(240, 220, 180), 500.f,
            272.f - static_cast<float>(n - 1) * 14.f,
            520.f, 28.f, STYLE_ITALIC
        );

        drawInputBox(
            window, bodyFont, input,
            "Type your answer and press ENTER",
            500.f, 356.f, now
        );

        drawFeedbackAt(426.f, 520.f);

        riddleHintButton.draw(window, mouse);
        riddleBackButton.draw(window, mouse);
    };

    // ---------- key popup ----------
    auto drawKeyPopup = [&](float now, sf::Vector2f mouse) {

        const float flick = flickerAt(now);

        drawBackdrop(now, 250.f, 90.f, 500.f, 470.f);
        drawFrame(window, 250.f, 90.f, 500.f, 470.f);

        drawTitle(window, headingFont, "KEY FOUND!", 30,
                  500.f, 148.f);
        drawDivider(window, 500.f, 180.f, 360.f);

        dialogGlow.setPosition({500.f, 262.f});
        dialogGlow.setScale({1.5f, 1.5f});
        dialogGlow.setColor(sf::Color(
            255, 255, 255,
            static_cast<std::uint8_t>(255.f * min(1.f, flick))));
        window.draw(dialogGlow, addBlend);

        window.draw(keyHead);
        window.draw(keyShaft);
        window.draw(keyToothOne);
        window.draw(keyToothTwo);

        drawLine(window, bodyFont, "THE MAIN DOOR KEY", 15,
                 GOLD_LIGHT, 500.f, 338.f, STYLE_BOLD, 3.f);

        drawParagraph(
            window, bodyFont,
            "The chest is open and the key is yours.\n"
            "Return to the room and face the Main Door.",
            17, TEXT_MAIN, 500.f, 380.f, 400.f, 28.f
        );

        keyContinueButton.draw(window, mouse);
    };

    // ---------- victory dialog ----------
    auto drawVictoryDialog = [&](float now, sf::Vector2f mouse,
                                 int displayedScore) {

        drawBackdrop(now, 190.f, 70.f, 620.f, 510.f);
        drawFrame(window, 190.f, 70.f, 620.f, 510.f);

        drawTitle(window, headingFont, "YOU ESCAPED!", 40,
                  500.f, 142.f);
        drawDivider(window, 500.f, 180.f, 440.f);

        drawLine(window, bodyFont,
                 "Even the ghost could not type that answer!",
                 21, TEXT_MAIN, 500.f, 222.f, STYLE_BOLD);

        drawParagraph(
            window, bodyFont,
            "You out-thought a clock, a painting with trust issues "
            "and a very smug chest. Somewhere in the walls, a "
            "ghost is rewriting its job description.",
            16, TEXT_SOFT, 500.f, 268.f, 480.f, 26.f
        );

        drawDivider(window, 500.f, 350.f, 300.f);

        const float statX[3] = {340.f, 500.f, 660.f};
        const string statLabel[3] =
            {"SCORE", "TIME", "HINTS USED"};
        const string statValue[3] = {
            to_string(displayedScore),
            formatTime(finalSeconds),
            to_string(hintPenalty / 5)
        };

        for (int i = 0; i < 3; i++) {

            drawLine(window, bodyFont, statLabel[i], 12,
                     GOLD, statX[i], 382.f, STYLE_BOLD, 2.5f);

            drawLine(window, bodyFont, statValue[i], 28,
                     GOLD_LIGHT, statX[i], 418.f, STYLE_BOLD);
        }

        playAgainButton.draw(window, mouse);
        exitButton.draw(window, mouse);
    };

    // ##############################################################
    //  REGION 8 : MAIN LOOP  (events -> update -> render)
    // ##############################################################

    while (window.isOpen()) {

        // ---------- events ----------

        while (const optional event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto* resized =
                event->getIf<sf::Event::Resized>())
                updateViewport(resized->size);

            if (const auto* key =
                event->getIf<sf::Event::KeyPressed>())
                handleKeyPressed(key);

            if (const auto* typed =
                event->getIf<sf::Event::TextEntered>())
                handleTextEntered(typed);

            if (const auto* mouse =
                event->getIf<sf::Event::MouseButtonPressed>())
                handleMouseClick(mouse);
        }

        // ---------- update (HUD values, animation clock, cursor) ----------

        const int displayedScore =
            max(0, player.getScore() - hintPenalty);

        scoreText.setString("SCORE: " + to_string(displayedScore));

        const int seconds =
            (screen == Screen::Win) ? finalSeconds
                                    : player.getElapsedSeconds();

        timerText.setString("TIME: " + formatTime(seconds));

        const float now = glowClock.getElapsedTime().asSeconds();

        const sf::Vector2f mouse = window.mapPixelToCoords(
            sf::Mouse::getPosition(window)
        );

        // ---------- render ----------

        window.clear();

        if (screen == Screen::Title) {

            drawTitleScreen(now, mouse);

            window.display();
            continue;
        }

        if (screen == Screen::Letter) {

            drawLetterScreen(now, mouse);

            window.display();
            continue;
        }

        drawRoom();

        switch (screen) {

            case Screen::Inspect:
                drawInspectDialog(now, mouse);
                break;

            case Screen::Inventory:
                drawInventoryDialog(now, mouse);
                break;

            case Screen::ChestCode:
                drawChestCodeDialog(now, mouse);
                break;

            case Screen::ChestRiddle:
            case Screen::DoorRiddle:
                drawRiddleDialog(now, mouse);
                break;

            case Screen::KeyPopup:
                drawKeyPopup(now, mouse);
                break;

            case Screen::Win:
                drawVictoryDialog(now, mouse, displayedScore);
                break;

            default:
                break;
        }

        window.display();
    }

    return 0;
}