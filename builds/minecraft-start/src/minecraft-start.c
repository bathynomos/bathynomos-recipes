// Starts Minecraft: Java Edition with PortableMC, which signs in, downloads the
// game and runs it. This program shows on the television what PortableMC says,
// and is used with a controller alone.
//
//     minecraft-start GAME-VERSION LANGUAGE [ARGUMENT OF PORTABLEMC...]
//
// LANGUAGE is one of the game, such as fr_fr. PortableMC is beside this program.
// An account that Microsoft confirmed on this console plays without a network.
// PMC_MC_DIR and PMC_MSA_DB_FILE, of PortableMC, have to be set.

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <fontconfig/fontconfig.h>
#include <qrcodegen.h>

#define MAX_FIELDS 8
#define MAX_ARGUMENTS 32
#define MAX_CHOICES 2
// How long the servers of Microsoft have to confirm an account that this console knows.
#define CONFIRMATION_MS 10000
#define SIGN_IN_PAGE "https://www.microsoft.com/link?otc="

enum text {
    TEXT_WAIT,
    TEXT_SIGN_IN,
    TEXT_SCAN,
    TEXT_CODE,
    TEXT_DOWNLOADING,
    TEXT_STARTING,
    TEXT_NEEDS_NETWORK,
    TEXT_NOT_OWNED,
    TEXT_DECLINED,
    TEXT_SIGN_IN_FAILED,
    TEXT_SIGN_IN_AGAIN,
    TEXT_NOT_INSTALLED,
    TEXT_TRY_AGAIN,
    TEXT_OTHER_ACCOUNT,
    TEXT_SIGN_IN_ACTION,
    TEXT_PLAY_OFFLINE,
    TEXT_QUIT,
    TEXTS
};

static const char *const ENGLISH[TEXTS] = {
    [TEXT_WAIT] = "One moment",
    [TEXT_SIGN_IN] = "Sign in to Microsoft",
    [TEXT_SCAN] = "On your phone, scan this picture, then sign in with the account that has Minecraft.",
    [TEXT_CODE] = "Or open microsoft.com/link and enter this code:",
    [TEXT_DOWNLOADING] = "Downloading Minecraft",
    [TEXT_STARTING] = "Starting Minecraft",
    [TEXT_NEEDS_NETWORK] = "The first time, Minecraft needs the Internet to sign you in.",
    [TEXT_NOT_OWNED] = "This account doesn't have Minecraft: Java Edition.",
    [TEXT_DECLINED] = "The sign-in was refused on your phone.",
    [TEXT_SIGN_IN_FAILED] = "Microsoft couldn't sign you in. Try again in a moment.",
    [TEXT_SIGN_IN_AGAIN] = "Microsoft asks you to sign in again.",
    [TEXT_NOT_INSTALLED] = "Minecraft couldn't be downloaded. Check the network and the free space.",
    [TEXT_TRY_AGAIN] = "Try again",
    [TEXT_OTHER_ACCOUNT] = "Use another account",
    [TEXT_SIGN_IN_ACTION] = "Sign in",
    [TEXT_PLAY_OFFLINE] = "Play offline",
    [TEXT_QUIT] = "Quit",
};

static const char *const FRENCH[TEXTS] = {
    [TEXT_WAIT] = "Un instant",
    [TEXT_SIGN_IN] = "Se connecter à Microsoft",
    [TEXT_SCAN] = "Sur votre téléphone, scannez cette image, puis connectez-vous avec le compte qui a Minecraft.",
    [TEXT_CODE] = "Ou ouvrez microsoft.com/link et entrez ce code\u00a0:",
    [TEXT_DOWNLOADING] = "Téléchargement de Minecraft",
    [TEXT_STARTING] = "Démarrage de Minecraft",
    [TEXT_NEEDS_NETWORK] = "La première fois, Minecraft a besoin d'Internet pour vous connecter.",
    [TEXT_NOT_OWNED] = "Ce compte n'a pas Minecraft\u00a0: Java Edition.",
    [TEXT_DECLINED] = "La connexion a été refusée sur votre téléphone.",
    [TEXT_SIGN_IN_FAILED] = "Microsoft n'a pas pu vous connecter. Réessayez dans un moment.",
    [TEXT_SIGN_IN_AGAIN] = "Microsoft vous demande de vous reconnecter.",
    [TEXT_NOT_INSTALLED] = "Minecraft n'a pas pu être téléchargé. Vérifiez le réseau et l'espace libre.",
    [TEXT_TRY_AGAIN] = "Réessayer",
    [TEXT_OTHER_ACCOUNT] = "Utiliser un autre compte",
    [TEXT_SIGN_IN_ACTION] = "Se connecter",
    [TEXT_PLAY_OFFLINE] = "Jouer hors ligne",
    [TEXT_QUIT] = "Quitter",
};

// What PortableMC is doing.
enum task {
    TASK_NONE,
    TASK_FIND_ACCOUNT,
    TASK_SIGN_IN,
    // The account that Microsoft refuses.
    TASK_FORGET,
    // The account that another one took the place of.
    TASK_REPLACE,
    TASK_PLAY,
    TASK_PLAY_OFFLINE,
};

enum action {
    ACTION_QUIT,
    ACTION_BEGIN,
    ACTION_SIGN_IN,
    ACTION_PLAY_OFFLINE,
};

struct choice {
    enum text label;
    enum action action;
};

static struct {
    const char *const *texts;
    const char *program;
    const char *version;
    char **arguments;
    int argument_count;

    SDL_Window *window;
    SDL_Renderer *renderer;
    char *font_file;
    long font_face;

    enum task task;
    SDL_Process *process;
    Uint64 started;
    char *line;
    size_t line_length;
    size_t line_capacity;
    // The first word of the first error of the task, or "failed" without a word.
    char error[64];

    char name[64];
    char uuid[64];
    char previous_uuid[64];
    bool confirmed;
    bool launched;
    int game_status;

    enum text message;
    char code[32];
    // From 0 to 1, or less than 0 when there is nothing to measure.
    float progress;
    struct choice choices[MAX_CHOICES];
    int choice_count;
    int focus;
    // What is on the screen is no longer right.
    bool stale;

    bool quit;
    int status;
} app;

static const SDL_Color BACKGROUND = {0x10, 0x11, 0x13, 0xff};
static const SDL_Color CONTROL = {0x22, 0x24, 0x28, 0xff};
static const SDL_Color PRIMARY = {0xf2, 0xf3, 0xf5, 0xff};
static const SDL_Color SECONDARY = {0xc3, 0xc6, 0xcc, 0xff};

static void show(enum text message) {
    app.message = message;
    app.code[0] = '\0';
    app.progress = -1;
    app.choice_count = 0;
    app.focus = 0;
    app.stale = true;
}

static void offer(enum text label, enum action action) {
    app.choices[app.choice_count++] = (struct choice){label, action};
}

static void show_problem(enum text message, enum text label, enum action action) {
    show(message);
    offer(label, action);
    offer(TEXT_QUIT, ACTION_QUIT);
}

// Runs PortableMC. The arguments end with NULL.
static void run(enum task task, const char *const *arguments) {
    const char *command[MAX_ARGUMENTS + 1] = {app.program, "--output", "machine"};
    int count = 3;
    while (*arguments && count < MAX_ARGUMENTS) command[count++] = *arguments++;

    app.task = task;
    app.started = SDL_GetTicks();
    app.error[0] = '\0';
    app.confirmed = false;
    app.line_length = 0;
    app.process = SDL_CreateProcess(command, true);
    if (!app.process) {
        SDL_Log("PortableMC did not start: %s", SDL_GetError());
        app.status = 1;
        app.quit = true;
    }
}

static void find_account(void) {
    show(TEXT_WAIT);
    app.name[0] = app.uuid[0] = '\0';
    run(TASK_FIND_ACCOUNT, (const char *const[]){"auth", "list", NULL});
}

static void sign_in(void) {
    show(TEXT_WAIT);
    SDL_strlcpy(app.previous_uuid, app.uuid, sizeof app.previous_uuid);
    run(TASK_SIGN_IN, (const char *const[]){"auth", "login", "--no-browser", NULL});
}

static void forget(enum task task, const char *uuid) {
    run(task, (const char *const[]){"auth", "forget", uuid, NULL});
}

static void play(bool online) {
    const char *arguments[MAX_ARGUMENTS] = {"start", app.version, "--uuid", app.uuid};
    int count = 4;
    if (online) {
        arguments[count++] = "--auth";
    } else {
        arguments[count++] = "--username";
        arguments[count++] = app.name;
        arguments[count++] = "--fetch-exclude-all";
    }
    for (int i = 0; i < app.argument_count && count < MAX_ARGUMENTS - 1; i++) arguments[count++] = app.arguments[i];
    arguments[count] = NULL;
    show(online ? TEXT_WAIT : TEXT_STARTING);
    run(online ? TASK_PLAY : TASK_PLAY_OFFLINE, arguments);
}

static void act(enum action action) {
    switch (action) {
    case ACTION_QUIT: app.quit = true; break;
    case ACTION_BEGIN: find_account(); break;
    case ACTION_SIGN_IN: sign_in(); break;
    case ACTION_PLAY_OFFLINE: play(false); break;
    }
}

// One line of PortableMC: a word, then its values, separated by tabs.
static void read_line(char *line) {
    char *fields[MAX_FIELDS] = {0};
    int count = 0;
    while (line && count < MAX_FIELDS) {
        fields[count++] = line;
        line = SDL_strchr(line, '\t');
        if (line) *line++ = '\0';
    }
    const char *event = fields[0];

    if (SDL_strncmp(event, "error_", 6) == 0) {
        if (!app.error[0]) SDL_strlcpy(app.error, event, sizeof app.error);
        SDL_Log("%s %s", event, fields[1] ? fields[1] : "");
    } else if (SDL_strcmp(event, "log_xml") == 0 && count > 5) {
        SDL_Log("[%s] %s", fields[1], fields[5]);
    } else if (SDL_strcmp(event, "log_raw") == 0 && count > 1) {
        SDL_Log("%s", fields[1]);
    } else if (SDL_strcmp(event, "sep") == 0) {
        // Above it are the names of the columns.
        app.name[0] = app.uuid[0] = '\0';
    } else if (SDL_strcmp(event, "row") == 0 && count > 2 && !app.uuid[0]) {
        SDL_strlcpy(app.name, fields[1], sizeof app.name);
        SDL_strlcpy(app.uuid, fields[2], sizeof app.uuid);
    } else if (SDL_strcmp(event, "auth_device_code") == 0 && count > 2) {
        show(TEXT_SIGN_IN);
        SDL_strlcpy(app.code, fields[2], sizeof app.code);
        offer(TEXT_QUIT, ACTION_QUIT);
    } else if (SDL_strcmp(event, "auth_account_authenticated") == 0 && count > 2) {
        SDL_strlcpy(app.uuid, fields[1], sizeof app.uuid);
    } else if (SDL_strcmp(event, "auth_account_refresh_token") == 0) {
        // Several more questions to Microsoft.
        app.started = SDL_GetTicks();
    } else if (SDL_strcmp(event, "auth_account_refreshed") == 0) {
        app.confirmed = true;
        show(TEXT_STARTING);
    } else if (SDL_strcmp(event, "download") == 0 && count > 2) {
        const char *total = SDL_strchr(fields[2], '/');
        double size = total ? SDL_atof(total + 1) : 0;
        app.message = TEXT_DOWNLOADING;
        app.progress = size > 0 ? (float)SDL_min(SDL_atof(fields[2]) / size, 1.0) : -1;
        app.stale = true;
    } else if (SDL_strcmp(event, "resources_downloaded") == 0) {
        show(TEXT_STARTING);
    } else if (SDL_strcmp(event, "launched") == 0) {
        app.launched = true;
    } else if (SDL_strcmp(event, "terminated") == 0 && count > 1) {
        app.game_status = SDL_atoi(fields[1]);
    }
}

static bool failed_with(const char *error) {
    return SDL_strcmp(app.error, error) == 0;
}

static void play_ended(void) {
    if (app.launched) {
        app.status = app.game_status;
        app.quit = true;
    } else if (app.task == TASK_PLAY && !app.confirmed) {
        if (failed_with("error_auth_does_not_own_game")) forget(TASK_FORGET, app.uuid);
        else if (failed_with("error_auth_unknown") || failed_with("error_auth_outdated_token")) {
            show(TEXT_SIGN_IN_AGAIN);
            offer(TEXT_SIGN_IN_ACTION, ACTION_SIGN_IN);
            offer(TEXT_PLAY_OFFLINE, ACTION_PLAY_OFFLINE);
        } else {
            play(false);
        }
    } else {
        show_problem(TEXT_NOT_INSTALLED, TEXT_TRY_AGAIN, ACTION_BEGIN);
    }
}

static void find_account_ended(void) {
    if (app.error[0]) {
        // Without a list that can be read, the player signs in again.
        if (failed_with("error_msa_database_corrupted")) SDL_RemovePath(SDL_getenv("PMC_MSA_DB_FILE"));
        app.uuid[0] = '\0';
        show_problem(TEXT_SIGN_IN_AGAIN, TEXT_SIGN_IN_ACTION, ACTION_SIGN_IN);
    } else if (app.uuid[0]) {
        play(true);
    } else {
        sign_in();
    }
}

static void sign_in_ended(void) {
    bool replaced = app.previous_uuid[0] && SDL_strcmp(app.previous_uuid, app.uuid) != 0;
    if (!app.error[0] && replaced) forget(TASK_REPLACE, app.previous_uuid);
    else if (!app.error[0]) find_account();
    else if (failed_with("error_auth_timed_out")) sign_in();
    else if (failed_with("error_auth_declined")) show_problem(TEXT_DECLINED, TEXT_TRY_AGAIN, ACTION_SIGN_IN);
    else if (failed_with("error_auth_does_not_own_game")) show_problem(TEXT_NOT_OWNED, TEXT_OTHER_ACCOUNT, ACTION_SIGN_IN);
    else if (failed_with("error_reqwest")) show_problem(TEXT_NEEDS_NETWORK, TEXT_TRY_AGAIN, ACTION_SIGN_IN);
    else show_problem(TEXT_SIGN_IN_FAILED, TEXT_TRY_AGAIN, ACTION_SIGN_IN);
}

static void task_ended(int exit_code) {
    enum task task = app.task;
    if (exit_code != 0 && !app.error[0]) SDL_strlcpy(app.error, "failed", sizeof app.error);
    SDL_DestroyProcess(app.process);
    app.process = NULL;
    switch (task) {
    case TASK_NONE: break;
    case TASK_FIND_ACCOUNT: find_account_ended(); break;
    case TASK_SIGN_IN: sign_in_ended(); break;
    case TASK_REPLACE: find_account(); break;
    case TASK_FORGET:
        app.uuid[0] = '\0';
        show_problem(TEXT_NOT_OWNED, TEXT_OTHER_ACCOUNT, ACTION_SIGN_IN);
        break;
    case TASK_PLAY:
    case TASK_PLAY_OFFLINE: play_ended(); break;
    }
}

static void listen(void) {
    char buffer[4096];
    SDL_IOStream *output = SDL_GetProcessOutput(app.process);
    size_t size;
    while ((size = SDL_ReadIO(output, buffer, sizeof buffer)) > 0) {
        for (size_t i = 0; i < size; i++) {
            if (app.line_length + 1 >= app.line_capacity) {
                app.line_capacity = app.line_capacity ? app.line_capacity * 2 : 4096;
                app.line = SDL_realloc(app.line, app.line_capacity);
                if (!app.line) SDL_TriggerBreakpoint();
            }
            if (buffer[i] != '\n') {
                app.line[app.line_length++] = buffer[i];
                continue;
            }
            app.line[app.line_length] = '\0';
            app.line_length = 0;
            read_line(app.line);
        }
    }
    int exit_code;
    if (SDL_GetIOStatus(output) != SDL_IO_STATUS_NOT_READY && SDL_WaitProcess(app.process, false, &exit_code)) {
        task_ended(exit_code);
    } else if (app.task == TASK_PLAY && !app.confirmed && SDL_GetTicks() - app.started > CONFIRMATION_MS) {
        SDL_KillProcess(app.process, true);
    }
}

static void find_font(const char *language) {
    char tag[8];
    SDL_strlcpy(tag, language, sizeof tag);
    char *region = SDL_strchr(tag, '_');
    if (region) *region = '-';

    FcPattern *wanted = FcNameParse((const FcChar8 *)"sans-serif:medium");
    FcPatternAddString(wanted, FC_LANG, (const FcChar8 *)tag);
    FcConfigSubstitute(NULL, wanted, FcMatchPattern);
    FcDefaultSubstitute(wanted);
    FcResult result;
    FcPattern *found = FcFontMatch(NULL, wanted, &result);
    FcChar8 *file;
    int face = 0;
    if (found && FcPatternGetString(found, FC_FILE, 0, &file) == FcResultMatch) {
        FcPatternGetInteger(found, FC_INDEX, 0, &face);
        app.font_file = SDL_strdup((const char *)file);
        app.font_face = face;
    }
    if (found) FcPatternDestroy(found);
    FcPatternDestroy(wanted);
}

static TTF_Font *open_font(float size) {
    SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_SetStringProperty(properties, TTF_PROP_FONT_CREATE_FILENAME_STRING, app.font_file);
    SDL_SetNumberProperty(properties, TTF_PROP_FONT_CREATE_FACE_NUMBER, app.font_face);
    SDL_SetFloatProperty(properties, TTF_PROP_FONT_CREATE_SIZE_FLOAT, size);
    TTF_Font *font = TTF_OpenFontWithProperties(properties);
    SDL_DestroyProperties(properties);
    return font;
}

// Draws a text from its top left corner, or centred on x, and returns its height.
static float draw_text(const char *text, float size, SDL_Color color, float x, float y, float width, bool centred) {
    float height = 0;
    TTF_Font *font = open_font(size);
    if (!font) return height;
    TTF_SetFontWrapAlignment(font, centred ? TTF_HORIZONTAL_ALIGN_CENTER : TTF_HORIZONTAL_ALIGN_LEFT);
    SDL_Surface *surface = TTF_RenderText_Blended_Wrapped(font, text, 0, color, (int)width);
    TTF_CloseFont(font);
    if (!surface) return height;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(app.renderer, surface);
    SDL_FRect place = {SDL_roundf(centred ? x - surface->w / 2.0f : x), SDL_roundf(y), surface->w, surface->h};
    height = place.h;
    SDL_RenderTexture(app.renderer, texture, NULL, &place);
    SDL_DestroyTexture(texture);
    SDL_DestroySurface(surface);
    return height;
}

static void fill(SDL_Color color, float x, float y, float width, float height) {
    SDL_SetRenderDrawColor(app.renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(app.renderer, &(SDL_FRect){x, y, width, height});
}

static void draw_code(float x, float y, float side) {
    char address[sizeof SIGN_IN_PAGE + sizeof app.code];
    uint8_t scratch[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
    uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
    SDL_snprintf(address, sizeof address, SIGN_IN_PAGE "%s", app.code);
    if (!qrcodegen_encodeText(address, scratch, code, qrcodegen_Ecc_MEDIUM, 1, 10, qrcodegen_Mask_AUTO, true)) return;

    // A code is read with a margin of four of its squares.
    int squares = qrcodegen_getSize(code) + 8;
    float square = SDL_floorf(side / squares);
    fill((SDL_Color){0xff, 0xff, 0xff, 0xff}, x, y, square * squares, square * squares);
    for (int row = 0; row < squares; row++) {
        for (int column = 0; column < squares; column++) {
            if (qrcodegen_getModule(code, column - 4, row - 4)) fill(BACKGROUND, x + column * square, y + row * square, square, square);
        }
    }
}

static void draw(void) {
    int width, height;
    SDL_GetRenderOutputSize(app.renderer, &width, &height);
    float unit = SDL_min(height / 1080.0f, width / 1440.0f);
    float middle = width / 2.0f;
    fill(BACKGROUND, 0, 0, width, height);

    float choices_y = height / 2.0f + 100 * unit;
    if (app.code[0]) {
        float side = 460 * unit;
        float left = middle - 660 * unit;
        float x = left + side + 80 * unit;
        float y = height / 2.0f - side / 2 - 60 * unit;
        float text_width = 780 * unit;
        draw_code(left, y, side);
        y += draw_text(app.texts[TEXT_SIGN_IN], 44 * unit, PRIMARY, x, y, text_width, false) + 28 * unit;
        y += draw_text(app.texts[TEXT_SCAN], 32 * unit, SECONDARY, x, y, text_width, false) + 28 * unit;
        y += draw_text(app.texts[TEXT_CODE], 32 * unit, SECONDARY, x, y, text_width, false) + 20 * unit;
        draw_text(app.code, 64 * unit, PRIMARY, x, y, text_width, false);
        choices_y = height / 2.0f + side / 2 + 20 * unit;
    } else {
        draw_text(app.texts[app.message], 44 * unit, PRIMARY, middle, height / 2.0f - 80 * unit, 1200 * unit, true);
        if (app.progress >= 0) {
            float track = 640 * unit;
            float y = height / 2.0f + 40 * unit;
            fill(CONTROL, middle - track / 2, y, track, 8 * unit);
            fill(PRIMARY, middle - track / 2, y, track * app.progress, 8 * unit);
        }
    }
    for (int i = 0; i < app.choice_count; i++) {
        float y = choices_y + i * 100 * unit;
        bool focused = i == app.focus;
        fill(focused ? PRIMARY : CONTROL, middle - 280 * unit, y, 560 * unit, 80 * unit);
        draw_text(app.texts[app.choices[i].label], 32 * unit, focused ? BACKGROUND : PRIMARY, middle, y + 18 * unit, 540 * unit, true);
    }
    SDL_RenderPresent(app.renderer);
}

static void close_window(void) {
    SDL_DestroyRenderer(app.renderer);
    SDL_DestroyWindow(app.window);
    app.renderer = NULL;
    app.window = NULL;
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

static void press(const SDL_GamepadButtonEvent *event) {
    if (!app.choice_count) return;
    switch (event->button) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP: app.focus = SDL_max(app.focus - 1, 0); return;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: app.focus = SDL_min(app.focus + 1, app.choice_count - 1); return;
    default: break;
    }
    // The button that confirms is the one its maker made for that.
    SDL_GamepadButtonLabel label = SDL_GetGamepadButtonLabel(SDL_GetGamepadFromID(event->which), event->button);
    if (label == SDL_GAMEPAD_BUTTON_LABEL_A || label == SDL_GAMEPAD_BUTTON_LABEL_CROSS) act(app.choices[app.focus].action);
}

static void handle(const SDL_Event *event) {
    app.stale = true;
    switch (event->type) {
    case SDL_EVENT_QUIT:
        // The game has been asked too, and saves the world before it ends.
        if (!app.launched) app.quit = true;
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        // The game has its window.
        if (app.launched) close_window();
        break;
    case SDL_EVENT_GAMEPAD_ADDED: SDL_OpenGamepad(event->gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED: SDL_CloseGamepad(SDL_GetGamepadFromID(event->gdevice.which)); break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: press(&event->gbutton); break;
    default: break;
    }
}

// The game reads its language in its options only.
static void set_language(const char *path, const char *language) {
    char *options = SDL_LoadFile(path, NULL);
    char *changed = NULL;
    char *line = options ? SDL_strstr(options, "lang:") : NULL;
    while (line && line != options && line[-1] != '\n') line = SDL_strstr(line + 1, "lang:");
    if (line) {
        const char *rest = SDL_strchr(line, '\n');
        *line = '\0';
        SDL_asprintf(&changed, "%slang:%s%s", options, language, rest ? rest : "\n");
    } else {
        SDL_asprintf(&changed, "%slang:%s\n", options ? options : "", language);
    }
    char *partial = NULL;
    SDL_asprintf(&partial, "%s.partial", path);
    if (!SDL_SaveFile(partial, changed, SDL_strlen(changed)) || !SDL_RenamePath(partial, path)) {
        SDL_Log("The language was not set: %s", SDL_GetError());
    }
    SDL_free(partial);
    SDL_free(changed);
    SDL_free(options);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        SDL_Log("usage: %s GAME-VERSION LANGUAGE [ARGUMENT OF PORTABLEMC...]", argv[0]);
        return 2;
    }
    const char *language = argv[2];
    app.version = argv[1];
    app.arguments = argv + 3;
    app.argument_count = argc - 3;
    app.texts = SDL_strncmp(language, "fr_", 3) == 0 ? FRENCH : ENGLISH;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD) || !TTF_Init()
        || !SDL_CreateWindowAndRenderer("Minecraft", 1280, 720, SDL_WINDOW_FULLSCREEN, &app.window, &app.renderer)) {
        SDL_Log("The window did not open: %s", SDL_GetError());
        return 1;
    }
    SDL_SetRenderVSync(app.renderer, 1);
    find_font(app.texts == FRENCH ? language : "en");

    char *program;
    SDL_asprintf(&program, "%sportablemc/portablemc", SDL_GetBasePath());
    app.program = program;
    char *options;
    SDL_asprintf(&options, "%s/options.txt", SDL_getenv("PMC_MC_DIR"));
    set_language(options, language);

    find_account();
    while (!app.quit) {
        SDL_Event event;
        if (SDL_WaitEventTimeout(&event, 50)) {
            do handle(&event);
            while (SDL_PollEvent(&event));
        }
        if (app.process) listen();
        if (app.window && app.stale) draw();
        app.stale = false;
    }
    if (app.process) SDL_KillProcess(app.process, false);
    return app.status;
}
