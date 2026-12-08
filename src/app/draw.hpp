// Draws a session, and says what's where on screen. Nothing here decides anything: it only reads.
#pragma once

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "asm/assembler.hpp"
#include "editor/architecture.hpp"
#include "editor/computer32_view.hpp"
#include "editor/computer_view.hpp"
#include "editor/lessons.hpp"
#include "editor/session.hpp"
#include "editor/text_edit.hpp"

namespace bancada::app {

struct Vec2 {
    float x = 0;
    float y = 0;
};

// Board coordinates to screen pixels. Zoom is continuous, around the point under the mouse.
struct Camera {
    float originX = 0;  // the board point at the screen's top-left corner
    float originY = 0;
    float cellPixels = 16;

    Vec2 toScreen(float x, float y) const { return {(x - originX) * cellPixels, (y - originY) * cellPixels}; }
    Vec2 toBoard(float x, float y) const { return {x / cellPixels + originX, y / cellPixels + originY}; }

    void pan(float dx, float dy) {
        originX -= dx / cellPixels;
        originY -= dy / cellPixels;
    }

    void zoomAt(float x, float y, float factor) {
        const Vec2 before = toBoard(x, y);
        cellPixels = std::clamp(cellPixels * factor, 0.25f, 64.0f);
        const Vec2 after = toBoard(x, y);
        originX += before.x - after.x;
        originY += before.y - after.y;
    }
};

constexpr float kPanelWidth = 204.0f;
constexpr float kToolbarHeight = 44.0f;
constexpr float kStatusHeight = 30.0f;
constexpr float kPaletteTop = 92.0f;  // the folder buttons start here, under the search box
constexpr float kFolderHeight = 26.0f;
constexpr float kFolderGap = 4.0f;
constexpr int kFolderColumns = 3;
constexpr float kTileWidth = 88.0f;
constexpr float kTileHeight = 76.0f;
constexpr float kTileGap = 8.0f;
inline constexpr SDL_FRect kSearchBox{12.0f, 52.0f, 180.0f, 30.0f};

// The ready-made things in the library's Exemplos folder.
enum class Example : std::uint8_t { None, Computer, Cpu, LedCircuit, TransistorNand, Blinker, Gallery };

// The library: folders of parts, each of which can be dragged onto the board. The last folder holds the
// project's own circuits, so the list depends on the session.
struct PaletteItem {
    editor::PartKind kind = editor::PartKind::Nand;
    editor::BoxId box = editor::kNoBox;
    editor::ChipId chip = 0;
    std::string name;
    bool newChip = false;  // the row that makes a new one
    bool circuit = false;  // one of the project's circuits
    Example example = Example::None;
};

struct PaletteGroup {
    std::string name;
    std::vector<PaletteItem> items;
};

// In a lesson the library offers only the lesson's parts.
struct LibraryLimit {
    std::vector<editor::PartKind> kinds;
    std::vector<editor::BoxId> boxes;
};

// With a filter, only the parts whose names contain it, ignoring case and accents. The folders stay, in the
// same order, so that a folder's place in the list doesn't depend on what's being searched for. With a
// limit, only the parts it allows, in the folders that still have any.
std::vector<PaletteGroup> paletteGroups(const editor::Session& session, const std::string& filter = {}, const LibraryLimit* limit = nullptr);

// One folder at a time, its parts as tiles two to a row. A search shows every part that matches instead.
struct PaletteView {
    int folder = 0;
    float scroll = 0;
    std::string filter;
    bool searching = false;
};

struct PaletteHit {
    int group = -1;
    int item = -1;  // -1 on the folder's button
};

// Rectangles are on screen. A tile may be scrolled out of sight, and one that isn't shown has no height.
SDL_FRect paletteFolderRect(int group);
float paletteListTop(const std::vector<PaletteGroup>& groups);
std::vector<PaletteHit> paletteShown(const std::vector<PaletteGroup>& groups, const PaletteView& view);
SDL_FRect paletteTileRect(const std::vector<PaletteGroup>& groups, const PaletteView& view, int group, int item);
PaletteHit paletteAt(const std::vector<PaletteGroup>& groups, const PaletteView& view, float x, float y, int height);
float paletteContentHeight(const std::vector<PaletteGroup>& groups, const PaletteView& view);

// The buttons along the top, so that nothing depends on a key the keyboard might not have.
// Home isn't about the simulation: it's the way back to the first screen.
enum class SimButton : std::uint8_t { None, RunPause, Step, Reset, Slower, Faster, SpeedLabel, Home, Save, Open };

enum class Icon : std::uint8_t {
    None, Trash, Copy, Cut, Paste, Rotate, Undo, Redo, Play, Pause, Step, Reset, Minus, Plus, ChevronRight, ChevronDown, Search, Home, Save, Folder
};

struct ToolButton {
    const char* label;  // shown when the mouse rests on it
    editor::Key key;
    float width;
    SimButton sim = SimButton::None;
    Icon icon = Icon::None;
    float gapAfter = 0.0f;
};

inline constexpr ToolButton kToolbar[] = {
    {"Tela inicial", editor::Key::Escape, 34, SimButton::Home, Icon::Home},
    {"Salvar o projeto (Ctrl+S)", editor::Key::Escape, 34, SimButton::Save, Icon::Save},
    {"Abrir um projeto (Ctrl+O)", editor::Key::Escape, 34, SimButton::Open, Icon::Folder, 18.0f},
    {"Apagar (Del)", editor::Key::Delete, 34, SimButton::None, Icon::Trash},
    {"Copiar (Ctrl+C)", editor::Key::Copy, 34, SimButton::None, Icon::Copy},
    {"Recortar (Ctrl+X)", editor::Key::Cut, 34, SimButton::None, Icon::Cut},
    {"Colar (Ctrl+V)", editor::Key::Paste, 34, SimButton::None, Icon::Paste},
    {"Girar (R)", editor::Key::Rotate, 34, SimButton::None, Icon::Rotate},
    {"Desfazer (Ctrl+Z)", editor::Key::Undo, 34, SimButton::None, Icon::Undo},
    {"Refazer (Ctrl+Y)", editor::Key::Redo, 34, SimButton::None, Icon::Redo, 18.0f},
    {"Rodar (Espa\u00e7o)", editor::Key::Escape, 34, SimButton::RunPause, Icon::Play},
    {"Avan\u00e7ar meio ciclo (N)", editor::Key::Escape, 34, SimButton::Step, Icon::Step},
    {"Zerar", editor::Key::Escape, 34, SimButton::Reset, Icon::Reset, 18.0f},
    {"Mais devagar", editor::Key::Escape, 28, SimButton::Slower, Icon::Minus},
    {"", editor::Key::Escape, 72, SimButton::SpeedLabel},
    {"Mais r\u00e1pido", editor::Key::Escape, 28, SimButton::Faster, Icon::Plus},
};

int toolbarAt(float x, float y);  // an index into kToolbar, or -1
float toolbarButtonX(int index);

// The panel on the right: the selected part's properties, above the truth table.
enum class PanelButton : std::uint8_t {
    None, InputsDown, InputsUp, BitsDown, BitsUp, AddressDown, AddressUp, SizeDown, SizeUp, EditName, EditValue, EditContents, OpenChip,
    EditProgram, LookInside
};

// Whether a part has an inside to look at: gates, boxes, chips, splitters and joiners.
bool canLookInside(const editor::Part& part);

// Inside a chip, over the board's top left: Voltar, and the way here, each circuit on it a click away.
struct TrailPiece {
    int index;  // -1 for Voltar, else an index into Session::trail()
    SDL_FRect rect;
};
std::vector<TrailPiece> trailPieces(SDL_Renderer* renderer, const editor::Session& session, float left, float top);
float boardTopFor(bool strip);  // where the board starts: under the toolbar, and under a lesson's or an example's strip

struct PanelControl {
    PanelButton button;
    SDL_FRect rect;
};

float rightPanelWidth(const editor::Session& session);
std::vector<PanelControl> panelControls(const editor::Session& session, float panelLeft);
PanelButton rightPanelAt(const editor::Session& session, float x, float y, int width);
SDL_FRect panelButtonRect(const editor::Session& session, PanelButton button, float panelLeft);
int truthRowsVisible(const editor::Session& session, int height);
// What a short name on a circuit means (We, Ce, Op0, Clk...), or nullptr when it isn't one of them.
const char* nameMeaning(std::string_view name);
// What one of the computers' chips is, by its name, or nullptr.
const char* chipAbout(std::string_view name);

struct LessonStrip;
struct ExampleStrip;
struct DebugView;
struct MemoryView;
struct QuizView;

// How close a computer's diagram is seen, in the X-ray and on the panel: 1 fits it whole.
struct XrayZoom {
    float zoom = 1.0f;
    float panX = 0.0f;
    float panY = 0.0f;
    bool hex = false;  // the values on the wires in hexadecimal, not decimal
};

struct InterfaceText {
    std::string hoverName;      // the pin or named part under the mouse, explained in the bottom bar when it can be
    bool programShown = false;  // the program editor is the view now
    const char* dataNote = "";
    const char* profile = "";
    const char* project = "";
    bool dirty = false;
    const char* note = nullptr;  // a passing message, shown instead of the usual hint
    bool noteIsError = false;
    bool showTable = true;
    int tableScroll = 0;
    bool showHelp = false;
    float mouseX = -1.0f;
    float mouseY = -1.0f;
    bool searching = false;
    const editor::ComputerState* computer = nullptr;  // a computer on this board, which the panel can show
    const editor::Computer32State* computer32 = nullptr;  // or the 32-bit one
    const std::string* console = nullptr;                 // what the 32-bit one printed with syscall
    const LessonStrip* lesson = nullptr;              // during a lesson
    const ExampleStrip* example = nullptr;            // while an example from the gallery is open
    const LibraryLimit* limit = nullptr;              // the library a lesson allows
    int view = 0;                                     // kViewBoard, kViewPanel or kViewXray
    int xrayStage = 0;                                // the step the X-ray shows, 0 to 5
    float xrayProgress = 0.0f;                        // seconds into it, for the values moving along the wires
    const DebugView* debug = nullptr;                 // the debugger beside the X-ray
    const MemoryView* memory = nullptr;               // the memory tab
    const QuizView* quiz = nullptr;                   // a lesson of questions, over the board
    XrayZoom zoom;                                    // the diagrams' zoom
    const char* reading = "";  // what the electric part under the mouse is doing
};

// An electric part's reading in a sentence: "Resistor 330 Ω: 3 V, 9,1 mA, 27,5 mW".
std::string describeReading(const editor::Part& part, const editor::PartReading& reading);

// The board, the panel that shows a computer running on it, or the X-ray of the instruction it's on.
constexpr int kViewBoard = 0;
constexpr int kViewPanel = 1;
constexpr int kViewXray = 2;
constexpr int kViewMemory = 3;  // the RAM, every word of it
constexpr int kViewCount = 4;
SDL_FRect viewSwitchRect(float rightEdge, int which);
SDL_FRect panelNextButton(const SDL_FRect& area);
SDL_FRect xrayStageRect(const SDL_FRect& area, int stage);  // the button for one of the six steps

// Where the X-ray's pieces go: the step's explanation in a column on the right; the bits, the diagram and the
// short names on the left. The panel's diagram takes the panel. Over a diagram: the zoom buttons, 0 farther,
// 1 closer, 2 back to fit.
struct XrayParts {
    SDL_FRect side;
    SDL_FRect strip;
    SDL_FRect plan;
    SDL_FRect legend;
};
XrayParts xrayParts(const SDL_FRect& area);
SDL_FRect panelPlanArea(const SDL_FRect& area);
SDL_FRect zoomButtonRect(const SDL_FRect& plan, int which);

// The debugger beside the X-ray, the way a debugger in an IDE looks: the program with the line about to
// run and the breakpoints, the registers with the ones the last instruction changed, the memory, and the
// buttons to run, pause and step.
constexpr float kDebugWidth = 340.0f;

// One instruction the 32-bit computer ran, for the panel's step by step: where it was and what it said, and what changed.
struct Step32 {
    std::string instruction;
    std::string effect;
};

struct DebugView {
    const std::vector<std::uint16_t>* breakpoints = nullptr;  // ROM addresses
    std::array<std::uint16_t, 8> before{};                    // the registers before the last instruction
    std::array<std::uint32_t, 32> before32{};                 // the same, on the 32-bit computer
    std::vector<std::uint32_t> memoryBefore32;                // and its RAM before the last instruction
    const std::vector<Step32>* steps = nullptr;               // what the instructions run so far did, on either computer
    int memoryRow = 0;                                        // the panel's memory list, scrolled
    std::vector<std::uint16_t> ramBefore16;                   // the 16-bit computer's whole RAM before the last instruction
    std::uint16_t outputBefore16 = 0;                         // and its output
    std::vector<std::uint16_t> memoryBefore;
    bool hasBefore = false;
    bool running = false;
    float glow = 0.0f;  // 1 just after an instruction ran, fading to 0: what it wrote lights up, then stays marked
    bool registersInDebugger = true;  // false where the view beside it shows every register already
};

// The memory tab: every word of a computer's RAM, eight to a row, the way MARS shows its data segment.
struct MemoryMark {
    std::uint32_t word = 0;
    std::string name;      // a .data label, or a register holding an address on that word
    bool pointer = false;  // a register: drawn in the wires' colour
};
struct MemoryRegister {
    std::string name;
    std::uint32_t value = 0;
    bool changed = false;  // by the last instruction
};
struct MemoryView {
    std::vector<MemoryRegister> registers;  // beside the RAM: every register, and the PC
    std::vector<std::uint32_t> words;
    std::vector<std::uint32_t> before;  // the RAM before the last instruction; empty when not known
    unsigned bits = 32;
    std::uint32_t base = 0, step = 4;   // a word's address: base + step × its place
    int accessed = -1;                  // the word the next load or store uses
    std::vector<MemoryMark> marks;
    std::vector<std::pair<std::string, int>> jumps;  // buttons that bring a word into view
    std::string note;                   // a line on how the addresses work
    bool hex = true;
    int firstRow = 0;
    float glow = 0.0f;  // as DebugView's
};
enum class MemoryChoice : std::uint8_t { None, Base, Jump };
struct MemoryHit {
    MemoryChoice choice = MemoryChoice::None;
    int jump = -1;
};
MemoryHit memoryViewAt(SDL_Renderer* renderer, const MemoryView& view, const SDL_FRect& area, float x, float y);
int memoryVisibleRows(SDL_Renderer* renderer, const MemoryView& view, const SDL_FRect& area);
void drawMemoryView(SDL_Renderer* renderer, const MemoryView& view, const SDL_FRect& area, float mouseX, float mouseY);

enum class DebugAction : std::uint8_t { None, Continue, Pause, Step, Stage, Reset, Breakpoint };

struct DebugHit {
    DebugAction action = DebugAction::None;
    std::uint16_t address = 0;  // for Breakpoint
};

DebugHit debuggerAt(const editor::ComputerState& state, const SDL_FRect& area, float x, float y, bool withRegisters = true);
void drawDebugger(SDL_Renderer* renderer, const editor::ComputerState& state, const DebugView& view, const SDL_FRect& area, float mouseX, float mouseY);

// The same for the 32-bit computer, and its panel: all 32 registers, the console, the data and the stack; and
// its X-ray, the textbook MIPS datapath.
DebugHit debugger32At(const editor::Computer32State& state, const SDL_FRect& area, float x, float y, bool withRegisters = true);
void drawDebugger32(SDL_Renderer* renderer, const editor::Computer32State& state, const DebugView& view, const std::string& console,
                    const SDL_FRect& area, float mouseX, float mouseY);
// The panel's memory box, and how far its list can scroll.
SDL_FRect panelMemoryArea(const SDL_FRect& area);  // the memory box under either computer's panel
int panelMemoryRows(const SDL_FRect& area);        // how many of its words it shows at once
int panel32MemoryMaxRow(const editor::Computer32State& state, const DebugView& debug, const SDL_FRect& area);
int panel16MemoryMaxRow(const editor::ComputerState& state, const DebugView& debug, const SDL_FRect& area);
void drawComputer32Panel(SDL_Renderer* renderer, const editor::Computer32State& state, const std::string& console, const DebugView* debug,
                         const SDL_FRect& area, float mouseX, float mouseY);
void drawXray32(SDL_Renderer* renderer, const editor::Computer32State& state, const SDL_FRect& area, int stage, float progress, float mouseX, float mouseY);

// The first screen. lessonsLine says how far the player got in the lessons.
// Portuguese and English are the language switch, top right: they don't leave the home screen.
enum class HomeChoice : std::uint8_t {
    None, Continue, New, Example, Open, Lessons, Program, Portuguese, English, Computers, Computer16, Computer32, Back,
    Inside16, Inside32,  // a computer seen whole, from the inside
    InsideLock,          // asks for the developer's password, which puts the two above on the page
};
// The home's first page, or, with computers set, the page that picks a computer to program.
HomeChoice homeAt(float x, float y, int width, int height, bool computers);
// "Por dentro" is closed until the developer's password is given: then its buttons are on the computers' page.
void showInsideOnMenu(bool open);
SDL_FRect insideLockRect(int width, int height);  // the button that asks for it

// What the lessons' card says: how far the player got, and the act that comes next.
struct HomeAct {
    std::string name;  // "Eletricidade"
    int done = 0;
    int total = 0;
    bool open = false;
};

struct HomeInfo {
    std::vector<HomeAct> acts;  // the course, act by act
    std::string lessonsLine;  // "8 de 55 exercícios feitos"
    std::string about;        // what the course has
    std::string next;         // the first act not finished, or ""
    int done = 0;
    int total = 0;
};
void drawHome(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, const HomeInfo& info, bool computers);

// "Por dentro": a computer drawn whole, every gate in its place, in frames that say what each part is. The
// same plan three ways: logic gates, the NANDs they're made of, or the transistors of those NANDs.
enum class InsideLevel : std::uint8_t { Gates, Nands, Transistors };
struct InsideView {
    const editor::Architecture* plan = nullptr;
    // Live: each signal's value now, for the wires to light like the board's, and the clock's buttons.
    const std::vector<std::uint8_t>* values = nullptr;
    bool running = false;
    bool clockHigh = false;
    std::string focus;  // the part it was opened on, for the title
    InsideLevel level = InsideLevel::Gates;
    float scale = 1.0f;    // screen pixels for one slot (a NAND)
    float originX = 0.0f;  // where the plan's top-left corner is on the screen
    float originY = 0.0f;
};
enum class InsideChoice : std::uint8_t { None, Back, Gates, Nands, Transistors, Closer, Farther, Whole, Run, Step };
InsideChoice insideAt(float x, float y, int width, int height, bool live = false);
// The view that shows this rectangle of the plan big, in the middle.
InsideView insideOn(const editor::Architecture& plan, const editor::ArchRect& rect, int width, int height);

// A splitter or a joiner from the inside: no gates, only wires, each bit to its place, with its value now.
struct BundleView {
    const editor::Part* part = nullptr;
    std::vector<std::uint64_t> values;  // on each of its pins
    std::vector<std::string> links;     // each piece: where its wire goes (a splitter) or comes from (a joiner); "" if nowhere
    std::string busLink;                // where the bus comes from (a splitter) or goes to (a joiner)
    std::string about;                  // the pieces grouped: "os bits 0 a 5 vão para Funct; ..."
};
SDL_FRect bundleBackRect(int width, int height);
void drawBundle(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, const BundleView& view);
SDL_FRect insidePlanArea(int width, int height);
// The scale and corner that show the whole plan.
InsideView insideWhole(const editor::Architecture& plan, int width, int height);
void drawInside(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, const InsideView& view);

// The gallery: every example, group by group in columns.
constexpr int kGalleryBack = -2;
constexpr int kGalleryGroupFirst = -1000;  // a folder on the left: kGalleryGroupFirst plus its index
int galleryAt(float x, float y, int width, int height, int group);  // an index into editor::galleryItems(), kGalleryBack, a folder, or -1
void drawGallery(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, int group);

// The lessons: the acts down the left, each with its progress and a lock until the one before is done;
// on the right, the chosen act's readings, each followed by its exercises.
struct LessonListView {
    int act = 0;
    float scroll = 0.0f;
    const std::vector<std::string>* finished = nullptr;
    bool confirming = false;  // the reset button was pressed once, and asks to be pressed again
    bool unlocked = false;    // the developer's switch: every act open, whatever is done
    bool denied = false;      // a wrong password was just typed
};
enum class LessonListKind : std::uint8_t { None, Back, Reset, Act, Reading, Exercise, Unlock, Planned };
struct LessonListHit {
    LessonListKind kind = LessonListKind::None;
    int index = -1;  // the act, the topic or the lesson
};
LessonListHit lessonListAt(float x, float y, int width, int height, const LessonListView& view);
float lessonListMaxScroll(int width, int height, const LessonListView& view);
void drawLessonList(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, const LessonListView& view);

// A reading: the theory of a topic, text and live circuits, before its exercises.
struct ReadingView {
    int topic = 0;
    float scroll = 0.0f;
    bool read = false;  // already read once
    int page = 0;       // the screen on show
    const std::vector<int>* answers = nullptr;  // per block, the option last chosen in its question, or -1
};
enum class ReadingButton : std::uint8_t { None, Back, Exercises, Previous, Next, Option, Figure };
struct ReadingHit {
    ReadingButton button = ReadingButton::None;
    int block = -1;   // Option and Figure: which block
    int option = -1;  // Option: which one
};
ReadingHit readingAt(SDL_Renderer* renderer, float x, float y, int width, int height, const ReadingView& view);
int readingPageCount(int topic);
bool readingPageDone(SDL_Renderer* renderer, int width, const ReadingView& view);  // every question of the screen answered right
// A click on a figure of the reading: the switch under it flips. False if there was none.
bool pressReadingFigure(SDL_Renderer* renderer, float x, float y, int width, const ReadingView& view, int block);
float readingMaxScroll(SDL_Renderer* renderer, int width, int height, const ReadingView& view);
void drawReading(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, const ReadingView& view);

// A part seen from the inside: how it is made, the way the gallery builds it, on a board that can be looked
// at, moved and zoomed, with switches that can be clicked, but that can't be changed. A double click on a
// gate or a ready part opens it; a double click on a part inside goes one level deeper.
struct PeekView {
    const editor::Session* session = nullptr;
    Camera camera;                      // in the board area's own pixels
    std::vector<std::string> trail;     // the parts opened, outermost first
    std::vector<std::string> versions;  // the ways it's built, on their buttons
    int version = 0;                    // the one on show
    std::string how;                    // how that one does it
};
enum class PeekChoice : std::uint8_t { None, Back, Version, Board };
struct PeekHit {
    PeekChoice choice = PeekChoice::None;
    int version = -1;
};
SDL_FRect peekBoardArea(int width, int height);
Camera peekFit(const editor::Session& session, int width, int height);
void drawPeek(SDL_Renderer* renderer, int width, int height, float mouseX, float mouseY, const PeekView& view);
PeekHit peekAt(SDL_Renderer* renderer, float x, float y, int width, int height, const PeekView& view);

// The strip over the board during a lesson: what it's about, the steps, and its buttons.
constexpr float kLessonStripHeight = 236.0f;
enum class LessonButton : std::uint8_t { None, Check, Hint, Restart, List, Next, Program, Reading };

struct LessonStrip {
    int index = 0;
    std::string message;   // shown under the steps
    bool passed = false;
    bool problem = false;  // the message says what's wrong
    bool hint = false;     // the message is a hint
    bool hasNext = false;
    bool program = false;  // a programming lesson: its first button opens the code editor
    int position = 0;           // this exercise among its act's, counted from 1
    std::vector<bool> actDone;  // each exercise of the act, in order: done or not
    bool hasReading = false;    // it belongs to a reading, which Ler a aula opens
};

LessonButton lessonStripAt(const SDL_FRect& area, const LessonStrip& strip, float x, float y);

// A lesson of questions, in the board's place: the question, its bits as lights with what each one is worth
// under it, the answer being typed, and whether it was right.
struct QuizView {
    const editor::Question* question = nullptr;  // none once every one is answered
    int number = 0;  // counted from 1
    int count = 0;
    std::string typed;
    bool wrong = false;
    bool right = false;
    bool badDigit = false;  // a key the base has no digit for was pressed
};

SDL_FRect quizArea(float rightEdge, int height);
SDL_FRect quizButtonRect(const SDL_FRect& area, const editor::Question* question);
void drawQuiz(SDL_Renderer* renderer, const SDL_FRect& area, const QuizView& quiz, float mouseX, float mouseY);
void drawLessonStrip(SDL_Renderer* renderer, const SDL_FRect& area, const LessonStrip& strip, float mouseX, float mouseY);

// The strip over the board while an example is open, as high as the lesson's: what the example is, how
// the version on the board works and what to try, and on the right a button for each version and one
// back to every example.
struct ExampleStrip {
    int item = 0;     // into editor::galleryItems()
    int version = 0;
};
constexpr int kExampleStripAll = -2;
constexpr int kExampleStripEdit = -3;  // a copy of the example, to change
int exampleStripAt(const SDL_FRect& area, const ExampleStrip& strip, float x, float y);  // a version, kExampleStripAll, or -1

// Over the panel and the X-ray, a program from the gallery says what it does: this much room, or none.
float programAboutHeight(const ExampleStrip* example, int view);
void drawExampleStrip(SDL_Renderer* renderer, const SDL_FRect& area, const ExampleStrip& strip, float mouseX, float mouseY);

struct ProfileList {
    std::vector<std::string> names;
    std::size_t current = 0;
    std::string typing;
};

constexpr float kProfileBoxWidth = 420.0f;
constexpr float kProfileRowHeight = 30.0f;

// The screen rectangle of a row in the profile list.
SDL_FRect profileRow(std::size_t row, std::size_t rows, int width, int height);

// The program editor covers the window: code on the left, the problems under it, and the instructions on
// the right, so that nobody has to leave to look one up.
constexpr float kCodeBarHeight = 40.0f;
constexpr float kCodeReferenceWidth = 348.0f;
constexpr float kCodeProblemsHeight = 104.0f;
constexpr float kCodeGutter = 52.0f;
constexpr float kCodeCharWidth = 8.0f;
constexpr float kCodeLineHeight = 20.0f;

struct CodeLayout {
    SDL_FRect help;
    SDL_FRect text;  // the code itself, without the line numbers
    SDL_FRect problems;
    SDL_FRect assemble;
    SDL_FRect close;
    SDL_FRect open;  // a text file into the editor (Importar)
    SDL_FRect save;  // the editor's text into a file (Exportar): only the text, never the project
    int lines = 1;  // how many fit
    int columns = 1;
};

CodeLayout codeLayout(int width, int height);

struct CodeView {
    const editor::TextEdit* text = nullptr;
    const std::vector<assembly::Error>* problems = nullptr;
    std::size_t words = 0;
    std::size_t capacity = 0;
    int scrollLine = 0;
    int scrollColumn = 0;
    const char* warning = "";
    bool help = false;        // the list of every instruction covers the code
    float helpScroll = 0.0f;
    // The column on the right has tabs: the lesson's task (in a lesson), the instructions, and the program as
    // blocks, one per word, the one running lit.
    int tab = 0;
    std::vector<std::uint16_t> program;  // the program as it assembles now
    bool mips = false;                     // the 32-bit computer's ROM: MIPS, with its own commands and help
    bool unrecorded = false;               // the text was changed after it last went into the ROM
    std::vector<std::uint32_t> program32;  // its program as it assembles now
    std::vector<int> lines;            // for each word, its line, counted from 1
    int runningLine = -1;              // the line the computer is on, when the ROM holds this very text
    int runningAddress = -1;
    int blocksFirst = 0;               // the first block shown: the list scrolls with the wheel
    // During a programming lesson, its task is the first tab.
    int lesson = -1;
    std::string lessonMessage;
    bool lessonPassed = false;
    bool lessonProblem = false;
};

// How far the instruction list scrolls.
float codeHelpMaxScroll(SDL_Renderer* renderer, int width, int height, bool mips);
// A click on the help's header: the scroll that shows the group clicked, or -1 for none. y is from the top of the editor.
float codeHelpGroupAt(SDL_Renderer* renderer, int width, int height, bool mips, float x, float y);

// The tabs of the editor's right column: which one is at this point, or -1.
constexpr int kCodeTabTask = 0;
constexpr int kCodeTabCommands = 1;
constexpr int kCodeTabBlocks = 2;
int codeTabAt(const CodeView& view, float x, float y, int width, int height);

// The Blocks tab: how many fit at once, and whether a point is over them (for the wheel).
int codeBlocksVisible(int width, int height, bool mips);
bool overCodeBlocks(int width, int height, float x, float y);

// The toolbar's button that shows the program, beside Placa, Painel and Raio-X.
SDL_FRect programSwitchRect(float rightEdge);

// Which problem is listed at this height, or -1.
int codeProblemAt(const CodeView& view, float y, int width, int height);

void drawCode(SDL_Renderer* renderer, const CodeView& view, int width, int height);

// Lets go of the font texture. Call before destroying the renderer.
void releaseDrawing();
void drawBoard(SDL_Renderer* renderer, const editor::Session& session, const Camera& camera, int width, int height);
void drawInterface(SDL_Renderer* renderer, const editor::Session& session, const PaletteView& palette, int width, int height,
                   const InterfaceText& text);
void drawProfiles(SDL_Renderer* renderer, const ProfileList& list, int width, int height);
// A field to type in. The unit, if any, stands after the text and isn't part of it.
void drawPrompt(SDL_Renderer* renderer, const char* title, const std::string& text, int width, int height, const char* unit = "");

}  // namespace bancada::app
