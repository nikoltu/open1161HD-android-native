package org.openbw.android;

import java.util.HashMap;
import java.util.Map;

/**
 * Launcher string translation (v0.80).
 *
 * The launcher builds every view programmatically and has no res/layout or
 * res/values at all, so Android string resources would add an XML layer without
 * removing any of the edits. A plain table also serves the native side, which
 * cannot reach resources, so both halves use the same mechanism.
 *
 * The KEY is the original Lithuanian text, because that is what the source
 * already contained; translating rather than re-keying meant the pass could not
 * accidentally alter a string's meaning. A key with no entry falls through
 * unchanged, so a missed string shows up in Lithuanian - visible, and harmless.
 *
 * Only strings that reach setText/setHint/dialog builders were wrapped.
 * Preference keys are never passed to those, so switching language cannot
 * rename a key and lose profiles or campaign progress.
 */
final class S {
    static final String EN = "en";
    static final String LT = "lt";
    private static String lang = EN;

    private S() {}

    static void setLanguage(String l) { lang = LT.equals(l) ? LT : EN; }
    static String language() { return lang; }

    static String t(String lithuanian) {
        if (LT.equals(lang)) return lithuanian;
        String en = EN_MAP.get(lithuanian);
        return en != null ? en : lithuanian;
    }

    /** A whole sentence with %s / %d slots, so each language keeps its own word order. */
    static String f(String lithuanian, Object... args) {
        return String.format(java.util.Locale.ROOT, t(lithuanian), args);
    }

    /** "n word" with the plural form of the current language (LT: 1 / 2–9 / 0,10–20 forms). */
    static String count(int n, String ltOne, String ltFew, String ltMany, String enOne, String enMany) {
        if (!LT.equals(lang)) return n + " " + (n == 1 ? enOne : enMany);
        int d = Math.abs(n) % 10, h = Math.abs(n) % 100;
        String w = d == 1 && h != 11 ? ltOne : d >= 2 && (h < 12 || h > 19) ? ltFew : ltMany;
        return n + " " + w;   // the number never wraps away from its word
    }

    private static final Map<String, String> EN_MAP = new HashMap<>();
    private static void p(String lt, String en) { EN_MAP.put(lt, en); }

    static {
        // --- tabs and chrome ---
        p("SINGLE PLAYER", "SINGLE PLAYER");
        p("MULTIPLAYER", "MULTIPLAYER");
        p("KAMPANIJA", "CAMPAIGN");
        p("MODAI", "MODS");
        p("REPLAY", "REPLAY");
        p("NUSTATYMAI", "SETTINGS");
        p("PRADĖTI ŽAIDIMĄ", "START GAME");
        p("Profilis (UserID):", "Profile (UserID):");
        p("Keisti", "Change");
        p("Naujas", "New");
        p("Naujas profilis", "New profile");
        p("Eksportuoti", "Export");
        p("Importuoti profilį", "Import");
        p("Importuoti profilį „%s“?", "Import profile \"%s\"?");
        p("Toks profilis jau yra: jo progresas ir statistika bus pakeisti.", "This profile already exists: its progress and statistics will be replaced.");
        p("Pakeisti", "Replace");
        p("Profilis išsaugotas.", "Profile saved.");
        p("Profilis importuotas. Įrašų: ", "Profile imported. Entries: ");
        p("Išsaugoti nepavyko: ", "Save failed: ");
        p("Importuoti nepavyko: ", "Import failed: ");
        p("neatpažintas formatas", "unrecognized format");
        p("nerasta įrašų", "no entries found");
        // --- launcher redesign F7: saved games + replays ---
        p("Išsaugoti replay'ai", "Saved replays");
        p("Paieška: vardas, žemėlapis, žaidėjas…", "Search: name, map, player…");
        p("+ Importuoti (.rep)", "+ Import (.rep)");
        p("Pasirink išsaugotą žaidimą kairėje.", "Pick a saved game on the left.");
        p("Išsaugotas žaidimas", "Saved game");
        p("Misija", "Mission");
        p("Žemėlapis", "Map");
        p("Žaidimo laikas", "Game time");
        p("Išsaugota", "Saved");
        p("Failas", "File");
        p("Tęsiant kampanijos seivą misija pažymima kaip dabartinė — įveikus ji gaus varnelę.", "Continuing a campaign save marks its mission as the current one — beating it earns the tick.");
        p("Pašalinti išsaugotą žaidimą?", "Delete the saved game?");
        p("Antraštė nenuskaityta", "Header unreadable");
        p("Paskutinis žaidimas", "Last game");
        p("Išsaugoti", "Save");
        p("klaida", "error");
        p("prieš AI — atkurti negalima", "vs AI — cannot be replayed");
        p("neišsaugotas", "unsaved");
        p("Trukmė", "Length");
        p("Data", "Date");
        p("Dydis", "Size");
        p("Žiūrėti", "Watch");
        // --- redundant-text pass ---
        p("Peržiūra neprieinama", "Preview unavailable");
        p("Iki 72 vienetų pažymėjime", "Up to 72 units in a selection");
        p("Kelių pastatų žymėjimas — pastatai vienoje selekcijoje", "Multi-building select — buildings share one selection");
        p("Hostai", "Hosts");
        p("Hostų nerasta. Kitame įrenginyje paspausk „Sukurti lobby“.", "No hosts found. On the other device press “Create lobby”.");
        p("Užrakinta — pirma įveik ankstesnę misiją.", "Locked — beat the previous mission first.");
        p("prieš AI", "vs AI");
        p("Įdiegta: ", "Installed: ");
        p("failas sugadintas, bandyk dar kartą", "the file is damaged, try again");
        p("Talpykla nepasiekiama: ", "Repository unreachable: ");
        p("Raktas lieka tik šiame įrenginyje.", "The key stays on this device only.");
        p("SC:R rasta — HD įjungta.", "SC:R found — HD on.");
        p("SC:R aplankas nustatytas", "SC:R folder set");
        p("Profiliai ir progresas lieka.", "Profiles and progress are kept.");
        p("Suteik „Visų failų prieigą“ ir vėl paspausk „Pasirinkti SC:R aplanką“.", "Grant “All files access”, then press “Select SC:R folder” again.");
        p("Tai ne SC:R įdiegimo aplankas. Pasirink aplanką, kuriame yra „data“ ir „.build.info“.", "This is not an SC:R install folder. Pick the folder that contains “data” and “.build.info”.");
        p("Originali meniu muzika.", "The original menu music.");
        p("Mygtukų ir skydelių garsai.", "Button and panel sounds.");
        p("Pastatai ir vienetai meta pakreiptą šešėlį.", "Buildings and units cast a slanted shadow.");
        p("0 = beveik plokščias.", "0 = almost flat.");
        p("Burtai, ugnis ir sprogimai apšviečia aplinką. Tik HD.", "Spells, fire and explosions light the surroundings. HD only.");
        p("0 = išjungta.", "0 = off.");
        p("HD2 grafika atrodo aštriau.", "HD2 graphics look sharper.");
        p("Per stipriai — triukšmas ir aureolės aplink kraštus.", "Too strong — noise and halos around edges.");
        p("Kontrastas, sodrumas, šiluma. 0 = išjungta.", "Contrast, saturation, warmth. 0 = off.");
        p("LAN sklandumas", "LAN smoothing");
        p("Sklandesnis vienetų judėjimas LAN žaidime.", "Smoother unit movement in a LAN game.");
        p("Veiksmų eilės mygtukas žaidimo ekrane.", "The order-queue button on the game screen.");
        p("Bakstelėjimas žemėje ar į priešą duoda komandą pažymėtiems.", "A tap on the ground or an enemy orders the selected units.");
        p("Išjunk, jei naudoji spalvotų ikonų modą.", "Turn off if you use a coloured-icon mod.");
        p("Veiksmai per minutę, po laikrodžiu.", "Actions per minute, under the clock.");
        p("Lieka tik šiame įrenginyje.", "Stays on this device only.");
        p("Visas žemėlapis matomas.", "The whole map is visible.");
        p("Naujas portretas kiekvieną kartą atidarius programą.", "A new portrait every time the app opens.");
        p("Patarėjas", "Advisor");
        p("SC:R įdiegimo aplankas", "SC:R install folder");
        p("Atrakina HD grafiką. Galima pridėti vėliau (Nustatymai ▸ Failai).", "Unlocks HD graphics. Can be added later (Settings ▸ Files).");
        p("Nepavyko sukurti lobby. Ar kitas žaidimas jau hostina?", "Could not create the lobby. Is another game already hosting?");
        p("Ryšys su hostu nutrūko.", "The connection to the host was lost.");
        // --- launcher redesign F9: menu audio ---
        p("MPQ failai rasti.", "MPQ files found.");
        p("Meniu muzika", "Menu music");
        p("Originali pagrindinio meniu muzika launcheryje (garsumas: Garsumas × Muzika).", "The original main-menu music in the launcher (volume: Volume × Music).");
        p("Reikia StarCraft.mpq arba BroodWar.mpq (CD archyvų) — be jų meniu tylus.", "Needs StarCraft.mpq or BroodWar.mpq (the CD archives) — without them the menu is silent.");
        p("Meniu garsai", "Menu sounds");
        p("Mygtukų ir skydelių garsai launcheryje (garsumas: Garsumas × Sąsajos garsai).", "Button and panel sounds in the launcher (volume: Volume × Interface sounds).");
        p("meniu garsas nutildytas · įjungti", "menu sound muted · unmute");
        p("meniu garsas įjungtas · nutildyti", "menu sound on · mute");
        // --- launcher redesign F8: settings ---
        p("Failai", "Files");
        p("Garsumas", "Volume");
        p("Muzika", "Music");
        p("Raiška", "Resolution");
        p("Grafika (HD)", "Graphics (HD)");
        p("SC:R aplankas nepasirinktas — HD valdikliai veiks tik pasirinkus jį (Failai).", "No SC:R folder selected — the HD controls only take effect once it is chosen (Files).");
        p("Veiksmų eilės mygtukas žaidimo HUD'e (kas eiles dėlioja tik S-Pen šoniniu mygtuku — gali slėpti).", "The order-queue button in the game HUD (hide it if you only queue with the S-Pen side button).");
        p("Žaidimo greitis", "Game speed");
        p("LAN žaidime galioja hosto greitis.", "A LAN game runs at the host's speed.");
        p("Rodyti", "Show");
        p("Licencijos", "Licences");
        p("Pilni trečiųjų šalių licencijų tekstai.", "Full third-party licence texts.");
        p("Profiliai, statistika ir kampanijos progresas NEBUS liesti.", "Profiles, statistics and campaign progress will NOT be touched.");
        // --- launcher redesign F7: mods ---
        p("Atnaujinti sąrašą", "Refresh list");
        p("+ Modas (.zip)", "+ Mod (.zip)");
        p("+ Botas (.so)", "+ Bot (.so)");
        p("Talpykla…", "Repository…");
        p("vykdomas kodas", "executable code");
        p("yra atnaujinimas", "update available");
        p("aktyvus", "active");
        p("Modas", "Mod");
        p("Teikia", "Provides");
        p("Priklausomybės", "Dependencies");
        p("Būsenos ženklai: ✓ aktyvus · ○ įdiegtas · ⟳ yra atnaujinimas · ↓ galima parsisiųsti", "Status marks: ✓ active · ○ installed · ⟳ update available · ↓ can be downloaded");
        // --- launcher redesign F7: campaign ---
        p("Peržaisti", "Replay");
        p("įveikta", "completed");
        p("dabartinė misija", "current mission");
        p("prieinama", "available");
        p("užrakinta", "locked");
        p("Pradėti misiją", "Start mission");
        p("Pasirink epizodą.", "Pick an episode.");
        // --- launcher redesign F7: LAN screens ---
        p("Prisijungti pagal IP…", "Join by IP…");
        p("Jungtis", "Connect");
        p("Tavo rasė", "Your race");
        p("Žaidėjų skaičius", "Number of players");
        p("SCBW2 taisyklės (nustato hostas, galioja visiems)", "SCBW2 rules (set by the host, apply to everyone)");
        p("Greitis imamas iš Nustatymų: ", "Speed comes from Settings: ");
        p("Prisijungę žaidėjai jį perima.", "Joining players adopt it.");
        p("Aktyvūs hostai (WiFi)", "Active hosts (WiFi)");
        p("Hostas neatsako: ", "No answer from host: ");
        p("neturi šio žemėlapio", "you lack this map");
        p("kita versija %s", "other version %s");
        p("modai skiriasi", "mods differ");
        p("Tinklas", "Network");
        p("laukia", "waiting");
        p("Laukiama žaidėjų…", "Waiting for players…");
        p("Visi pasiruošę.", "Everyone is ready.");
        p("Laukiama pasirengimo: ", "Waiting for ready: ");
        p("Pasirink hostą sąraše.", "Pick a host in the list.");
        p("Pasirinktas hostas: ", "Selected host: ");
        p("Pradėti", "Start");
        // --- launcher redesign F7: single player screen ---
        p("Importuoti žemėlapį", "Import a map");
        p("Žemėlapiai", "Maps");
        p("Pasirink žemėlapį kairėje.", "Pick a map on the left.");
        p("Žaidėjai", "Players");
        p("AI ir režimas", "AI and mode");
        p("Žaidėjų", "Players");
        p("Dvi komandos", "Two teams");
        p("AI lygis", "AI level");
        p("SCBW2 taisyklės", "SCBW2 rules");
        p("Kelių pastatų žymėjimas", "Multi-building select");
        p("Palaikyk taisyklę — paaiškinimas.", "Long-press a rule for its description.");
        p("Originalus", "Original");
        p("Importuoti botą…", "Import a bot…");
        p("Daugiau", "More");
        p("tu", "you");
        p("iki ", "up to ");
        p("žaidėjų", "players");
        p("žaidėjams tinka", "players · fitting");
        p("Komanda A", "Team A");
        p("Komanda B", "Team B");
        p("Peržiūra neprieinama (native biblioteka)", "Preview unavailable (native library)");
        // --- launcher redesign F6: shell (rail) + first-run window ---
        p("Vienas žaidėjas", "Single player");
        p("Tinklas (LAN)", "Network (LAN)");
        p("Modai", "Mods");
        p("Replay'ai", "Replays");
        p("Nustatymai", "Settings");
        p("Melee · laisva kova", "Melee · free for all");
        p("Tame pačiame WiFi tinkle", "On the same WiFi network");
        p("Šeši epizodai", "Six episodes");
        p("Modai ir botai", "Mods and bots");
        p("Įrašytos partijos", "Recorded games");
        p("Tęsk nuo ten, kur baigei", "Continue where you left off");
        p("Pergalės", "Wins");
        p("SC:R nepasirinkta · SD", "SC:R not selected · SD");
        p("Pradėti žaidimą", "Start game");
        p("žemėlapis nepasirinktas", "no map selected");
        p("Botas", "Bot");
        p("Originalus AI", "Original AI");
        p("žaidėjai", "players");
        p("Pirmas paleidimas", "First run");
        p("Pasirink savo žaidimo failus", "Choose your game files");
        p("Programa neturi ir nesiunčia jokių žaidimo failų — juos nurodai pats iš savo legalios kopijos.", "The app neither ships nor downloads any game files — you point it at your own legal copy.");
        p("būtina", "required");
        p("nebūtina", "optional");
        p("patikrinta", "verified");
        p("nepasirinkta", "not selected");
        p("pagrindiniai duomenys, portretai, meniu garsai", "core data, portraits, menu sounds");
        p("Brood War unitai ir portretai", "Brood War units and portraits");
        p("1.16.1 pataisos", "1.16.1 patch data");
        p("nebūtina · kampanijos, žemėlapiai, muzika", "optional · campaigns, maps, music");
        p("nebūtina · BW kampanijos, muzika", "optional · BW campaigns, music");
        p("trūksta", "missing");
        p("nėra", "none");
        p("Atrakina: žaidimą, portretus, meniu garsus. Su abiem nebūtinais archyvais — kampanijas, 38 žemėlapius ir muziką.", "Unlocks: the game, portraits, menu sounds. With both optional archives — campaigns, 38 maps and music.");
        p("Aplankas", "Folder");
        p("SC:R įdiegimo šaknis (skaitoma vietoje, nekopijuojama)", "SC:R install root (read in place, not copied)");
        p("nepasirinktas", "not selected");
        p("Turinys", "Contents");
        p("nerasta", "not found");
        p("Prieiga", "Access");
        p("„Visų failų prieiga“", "“All files access”");
        p("suteikta", "granted");
        p("dar neprašyta", "not requested yet");
        p("Atrakina: HD grafiką (HD2 / FULL HD), HD portretus, originalų šriftą. Be jos viskas veikia SD pakopa.", "Unlocks: HD graphics (HD2 / FULL HD), HD portraits, the original font. Without it everything runs on the SD tier.");
        p("Galima pridėti vėliau: Nustatymai ▸ Failai.", "Can be added later: Settings ▸ Files.");
        p("patikrinta · HD įjungta", "verified · HD on");
        p("Išeiti", "Exit");
        // --- launcher redesign F1-F2: profile card + portrait gallery ---
        p("Profilis", "Profile");
        p("  ·  paliesk — profilis ir portretai", "  ·  tap — profile and portraits");
        p("paliesk — profilis", "tap — profile");
        p("Palietus — „kalbantis“ klipas.", "Tap to play the talking clip.");
        p("Portretai atsiras importavus žaidimo failus.", "Portraits appear once the game files are imported.");
        p("Keisti portretą", "Change portrait");
        p("Portretas: ", "Portrait: ");
        p("režimas: ", "mode: ");
        p("atsitiktinis kaskart", "random each time");
        p("fiksuotas", "fixed");
        p("Pergalės pagal rasę", "Wins by race");
        p("%d žaid.", "%d games");
        p("Kampanijos", "Campaigns");
        p("Pervardyti", "Rename");
        p("Pervardyti profilį", "Rename profile");
        p("Kitas profilis", "Switch profile");
        p("Kitas", "Switch");
        p("Toks profilis jau yra.", "A profile with this name already exists.");
        p("Portretų galerija", "Portrait gallery");
        p("Režimas", "Mode");
        p("Fiksuotas", "Fixed");
        p("Atsitiktinis kaskart", "Random each time");
        p("Atsitiktinis: karių, herojų ir patarėjų portretas metamas vieną kartą paleidus launcherį.", "Random: a unit, hero or advisor portrait is rolled once per launcher start.");
        p("Pasirinkti", "Select");
        p("portretai", "portraits");
        p("Ramybė", "Idle");
        p("Kalbantis", "Talking");
        p("Kariai ir technika", "Troops and vehicles");
        p("Pastatai (bendras patarėjas)", "Buildings (shared advisor)");
        p("Herojai", "Heroes");
        p("Padarai", "Creatures");
        p("Kariai ir laivai", "Warriors and ships");
        p("Zerg patarėjas", "Zerg advisor");
        p("Pasirinkite profilį", "Choose a profile");
        p("Vardas (rodomas žaidime)", "Name (shown in game)");
        p("Statistika (", "Statistics (");
        p("Žaidimų: %s", "Games: %s");
        p("Gerai", "OK");
        p("Baigti", "Quit");
        p("Atšaukti", "Cancel");
        p("Uždaryti", "Close");
        p("Grįžti", "Back");
        p("Tęsti", "Continue");
        p("Kitas scenarijus:", "Next scenario:");
        p("Kitas scenarijus nerastas:", "Next scenario not found:");
        p("Į meniu", "To menu");
        p("Palikti", "Leave");

        // --- single player ---
        p("Importuoti Žemėlapius", "Import maps");
        p("Režimas (melee):", "Mode (melee):");
        p("Režimas:", "Mode:");
        p("Priešininkai:", "Opponents:");
        p("Žaidėjų skaičius:", "Number of players:");
        p("Žaidėjai ir rasės:", "Players and races:");
        p("Žaidėjai:", "Players:");
        p("Žaidėjų ", "Players ");
        p("Dvi komandos (kitaip FFA)", "Two teams (otherwise FFA)");
        p("Žemėlapiai:", "Maps:");
        p("Žemėlapis:", "Map:");
        p("Žemėlapis: ", "Map: ");
        p("Žemėlapis:  ", "Map:  ");
        p("vs AI (kompiuteris)", "vs AI (computer)");
        p("Botas: ", "Bot: ");
        p("AI: ", "AI: ");
        p("Labai lengvas", "Very easy");
        p("Lengvas", "Easy");
        p("Vidutinis", "Medium");
        p("Sunkus", "Hard");
        p("Pasirinkite botą", "Choose a bot");
        p("Importuoti botą", "Import a bot");
        p("Be AI", "No AI");
        p("(tu)", "(you)");

        // --- multiplayer / LAN ---
        p("Sukurti lobby", "Create lobby");
        p("Sukurti", "Create");
        p("Ieškoti hostų", "Find hosts");
        p("Ieškoti / atnaujinti", "Search / refresh");
        p("Rasti hostai", "Hosts found");
        p("Hostų nerasta. Kitame įrenginyje: Create → Sukurti lobby.",
          "No hosts found. On the other device: Create -> Create lobby.");
        p("Mano IP: ", "My IP: ");
        p("LAN Lobby — ", "LAN Lobby - ");
        p("Pasiruošti", "Ready");
        p("Ieškoma...", "Searching...");
        p("Ieškoma…", "Searching...");
        p("Vieta %d", "Slot %d");

        // --- campaign ---
        p("Kampanija — pasirink epizodą:", "Campaign - choose an episode:");
        p("‹ Epizodai", "< Episodes");
        p("Žaisti misiją", "Play mission");
        p("Misija įveikta!", "Mission complete!");
        p("Kampanija baigta!", "Campaign complete!");
        p("Sveikiname — įveikei visą epizodą!", "Congratulations - you finished the episode!");
        p("Kita misija:\n", "Next mission:\n");
        p("(nėra aprašymo šiam žemėlapiui)", "(no description for this map)");
        p("Kraunama...", "Loading...");
        p("Kraunama…", "Loading...");
        p("misijų", "missions");

        // --- mods ---
        p("Visi", "All");
        p("Aktyvūs", "Active");
        p("Įdiegtieji", "Installed");   // filter label; "Įdiegti" (verb) = Install, below
        p("Talpykloje", "In repository");
        p("Paieška...", "Search...");
        p("Paieška…", "Search...");
        p("+ .zip", "+ .zip");
        p("Modų talpyklos adresas", "Mod repository address");
        p("Talpyklos adresas…", "Repository address...");
        p("https://.../mods  (index.json vieta)", "https://.../mods  (index.json location)");
        p("Pasirink modą iš sąrašo kairėje.", "Pick a mod from the list on the left.");
        p("Aktyvuoti", "Activate");
        p("Išjungti", "Disable");
        p("Pašalinti", "Remove");
        p("Pašalinti modą?", "Remove mod?");
        p("Parsisiųsti", "Download");
        p("Atnaujinti", "Update");
        p("Priklausomybės: ", "Dependencies: ");
        p("Diegiamas modas: ", "Installing mod: ");
        p("Siunčiama…", "Downloading...");
        p("Siunčiama… ", "Downloading... ");
        p("Išskleidžiama…", "Extracting...");
        p("Ruošiamasi…", "Preparing...");
        p("Nepavyko pašalinti.", "Could not remove.");

        // --- replay ---
        p("+ Importuoti", "+ Import");
        p("Importuoti Replay", "Import replay");
        p("Pasirink replay iš sąrašo kairėje.", "Pick a replay from the list on the left.");
        p("ŽIŪRĖTI", "WATCH");
        p("Pašalinti replay?", "Remove replay?");
        p("(nėra replay failų)", "(no replay files)");
        p("(nėra atitinkančių paieškai)", "(nothing matches the search)");
        p("Antraštė nenuskaityta: ", "Header unreadable: ");
        p("Žaidimas prieš kompiuterį — jo atkurti negalima.",
          "This is a game against the computer - it cannot be replayed.");
        p("Trukmė: ", "Duration: ");

        // --- settings ---
        p("Kalba", "Language");
        p("Garsas", "Sound");
        p("Grafika", "Graphics");
        p("Valdymas", "Controls");
        p("Sąsaja", "Interface");
        p("Žaidimas", "Game");
        p("Duomenys", "Data");
        p("Apie", "About");
        p("Kūrėjams", "Dev");
        p("Garsumas: ", "Volume: ");
        p("Muzika: ", "Music: ");
        p("Raiška:", "Resolution:");
        p("Valdymas:", "Controls:");
        p("Sąsaja:", "Interface:");
        p("Rodyti QUEUE mygtuką", "Show the QUEUE button");
        p("Rodyti SHIFT mygtuką", "Show the SHIFT button");
        p("Klasikiniame HUD: komandų eilės ir pažymėjimo papildymo mygtukas.", "Classic HUD: the button that queues orders and adds to the selection.");
        p("Žaidimo HUD", "In-game HUD");
        p("HUD stilius", "HUD style");
        p("Paleidimo ekranas", "Start-up screen");
        p("Žaidimo pradžios paveikslas iš jūsų failų. HD — iš SC:R failų.", "The game's title picture from your files. HD: from the SC:R files.");
        p("Išjungtas", "Off");
        p("Lietimo HUD: komandų ratas po pirštu, dokas kampe, be juostos apačioje.", "Touch HUD: a command wheel under your finger, a dock in the corner, no bar at the bottom.");
        p("Klasikinis", "Classic");
        p("Lietimo", "Touch");
        p("Toliau — tik lietimo HUD.", "Below: the touch HUD only.");
        p("Laikysena", "Posture");
        p("Rankose: lankinis dokas prie nykščio, RATAS fiksatorius, kameros svirtelė.", "In hands: an arc dock at the thumb, the WHEEL latch, a camera stick.");
        p("Ant stalo / rašiklis", "On a desk / pen");
        p("Rankose", "In hands");
        p("Komandų dokas", "Command dock");
        p("Pagal laikyseną", "By posture");
        p("Lankas", "Arc");
        p("Rato delsa", "Wheel delay");
        p("Kiek laikyti pirštą, kol atsidaro ratas.", "How long to hold before the wheel opens.");
        p("Rašiklio mygtukas", "Pen button");
        p("Ratas: mygtukas + prisilietimas atidaro ratą iš karto.", "Wheel: button + touch opens the wheel at once.");
        p("Ratas", "Wheel");
        p("Fiksatorius ir svirtelė visur", "Latch and stick everywhere");
        p("RATAS fiksatorius ir kameros svirtelė ir laikysenoje „Ant stalo“.", "The WHEEL latch and the camera stick in the desk posture too.");
        p("Užrašai po doko ikonomis", "Labels under the dock icons");
        p("Kairiarankis", "Left-handed");
        p("Dokas kairėje, minimapas dešinėje.", "Dock on the left, minimap on the right.");
        p("HUD mastelis", "HUD scale");
        p("Vibracija", "Vibration");
        p("Rodyti visas 10 grupių", "Show all 10 groups");
        p("Išjungus — tik užpildytos grupės.", "Off: only the groups that hold units.");
        p("LEGACY UI (senas HUD)", "LEGACY UI (old HUD)");
        p("RGBA sprite'ai (HD pamatas)", "RGBA sprites (HD foundation)");
        p("Rodyti resursų kiekį žemėlapyje", "Show resource amounts on the map");
        p("Virš mineralų ir dujų rodomi likučiai bei dirbančių darbininkų skaičius.",
          "Remaining minerals/gas and worker saturation are shown over the field.");
        p("Žaidimo greitis:", "Game speed:");
        // The six speed names are VALUES, not captions: they come out of
        // SetupActivity.SPEED_NAMES and are pasted into the settings dropdown,
        // the LAN host cards and the join list. Wrapping the call sites was not
        // enough -- the strings themselves had to be translatable, or the
        // English UI kept saying "speed: Normalus".
        p("Pasiruošęs", "Ready");
        // v0.83.008 (S1.1): the native-code consent dialog. Added WITH the
        // feature, not after it -- the v0.83.001 lesson was that call sites
        // wrapped in S.t() still read Lithuanian when the table has no entry.
        p("Įdiegti vykdomą kodą?", "Install executable code?");
        p("Šiame mode yra vykdomo kodo (botų bibliotekų):",
          "This mod contains executable code (bot libraries):");
        p("Jos veiks su visomis šios programos teisėmis. Diegti jas tik jei pasitiki šaltiniu.",
          "They will run with all of this app's permissions. Install only if you trust the source.");
        p("Įdiegti", "Install");
        p("Praleisti", "Skip");
        p("botų bibliotekos praleistos (nepatvirtinta)", "bot libraries skipped (not approved)");
        // v0.83.009 (S1.2/S1.3): compatibility gate + exclusive-category swap.
        p("Nesuderinamas modas", "Incompatible mod");
        p("Modui reikia naujesnės programos versijos (versionCode ≥ %d)",
          "This mod needs a newer app version (versionCode >= %d)");
        p("Modas skirtas senesnei programos versijai (versionCode ≤ %d)",
          "This mod targets an older app version (versionCode <= %d)");
        p("Ta pati kategorija jau užimta", "That category is already taken");
        p("Šias kategorijas jau teikia kitas aktyvus modas:",
          "These categories are already provided by another active mod:");
        p("Variklis kiekvienai kategorijai naudoja tik VIENĄ modą. Pakeisti?",
          "The engine uses only ONE mod per category. Replace?");
        p("Pakeisti", "Replace");
        p("Teikia: ", "Provides: ");
        // v0.83.010 (S1.5): repository address + token, integrity check.
        p("https://…/mods  (openbw-<versionCode>.json vieta)",
          "https://…/mods  (where openbw-<versionCode>.json lives)");
        p("Prieigos raktas (privačiai saugyklai; nebūtinas)",
          "Access token (for a private repository; optional)");
        p("Raktas lieka tik šiame įrenginyje. Indeksas imamas pagal versiją: openbw-",
          "The token stays on this device only. The index is fetched by version: openbw-");
        p("Išsaugoti + gauti", "Save + fetch");
        p("Tikrinama…", "Verifying…");
        p("kontrolinė suma nesutampa (failas sugadintas arba pakeistas)",
          "checksum mismatch (the file is damaged or was replaced)");
        p("privačiai saugyklai reikia prieigos rakto", "a private repository needs an access token");
        p("privatiems modams reikia prieigos kodo", "private mods need an access code");
        p("(nėra modų)", "(no mods)");
        p("prieigos kodas netinka", "the access code is not valid");
        p("Prieigos kodas (privatiems modams; nebūtinas)", "Access code (for private mods; optional)");
        p("Kodas lieka tik šiame įrenginyje.", "The code stays on this device only.");
        p("prieigos raktas atmestas", "access token rejected");
        p("Nerastas failas Release'e: ", "File not found in the release: ");
        p("(* — tik vienas modas kategorijai)", "(* — one mod per category)");
        p("⚠ Šiame mode yra vykdomo kodo (botų)", "⚠ This mod contains executable code (bots)");
        // v0.83.001: found by reading the Settings screen on the tablet in
        // English. Every one of these was already wrapped in S.t() -- the call
        // sites were fine, the TABLE was missing the entry, so they fell
        // through to Lithuanian -- the "coverage not proven" caveat from v0.80,
        // now with concrete holes filled.
        p("Rodyti saturaciją", "Show worker saturation");
        p("Kiek darbininkų dirba prie mineralų klasterio ir prie dujų.",
          "How many workers are on each mineral cluster and on gas.");
        p("Pilkos įrangos ikonos", "Grey equipment icons");
        p("Nuspalvina Unit Display ekipuotės ikonas pilkai virš bet kokio ikonų pako. "
          + "Išjunk, jei naudoji spalvotų ikonų modą.",
          "Draws the Unit Display equipment icons grey on top of any icon pack. "
          + "Turn off if you use a colour icon mod.");
        p("Įrenginys: ", "Device: ");
        p("Reikalauja StarCraft: Brood War 1.16.1 MPQ (importuoti aukščiau).",
          "Requires StarCraft: Brood War 1.16.1 MPQ files (import above).");
        // open1161HD Faze 6: identity/credits body (one key -> translatable).
        p("Geriausias kosmoso RTS.\n"
        + "openBW+ (OpenBW-Android) atšaka.\n\n"
        + "Variklis: OpenBW — atviro kodo RTS variklis.\n\n"
        + "Naudoja jūsų paties žaidimo duomenų failus.",
          "The best space RTS.\n"
        + "A fork of openBW+ (OpenBW-Android).\n\n"
        + "Engine: OpenBW — the open-source RTS engine.\n\n"
        + "Uses your own game data files.");
        p("Atstatyti numatytus nustatymus", "Restore default settings");
        p("Atstatyti nustatymus?", "Restore settings?");
        p("Atstatyti", "Restore");
        p("Garsas, grafika, valdymas ir greitis grįš į numatytus. ",
          "Sound, graphics, controls and speed will return to their defaults. ");
        p("Atrakinti visas kampanijos misijas", "Unlock all campaign missions");
        p("Leidžia žaisti bet kurią misiją nebaigus ankstesnės.",
          "Lets you play any mission without finishing the previous one.");
        p("Išjungti karo rūką (Fog of War)", "Disable fog of war");
        p("Visas žemėlapis matomas. Determinizmui saugu - keičia tik vaizdą.",
          "The whole map is visible. Safe for determinism - presentation only.");
        p("Rodyti mastelio mygtukus", "Show zoom buttons");
        p("Ekrane rodomi - / + mygtukai. Mastelį dviem pirštais keisti galima ir be jų.",
          "On-screen - / + buttons. Pinch-zoom works without them.");
        p("Atsitiktinė", "Random");
        // v0.81.003: found by reading the launcher on a tablet, not by grep --
        // these reach setText through string concatenation, so the original
        // pass that wrapped whole literals walked straight past them.
        p("Prisijungti", "Join");
        p("WiFi tinkle", "on WiFi");
        p("Tavo rasė:", "Your race:");
        p("Aktyvūs hostai (WiFi):", "Active hosts (WiFi):");
        p("greitis: ", "speed: ");
        p("  —  spausk, kad prisijungtum", "  —  tap to join");
        p("Neturi šio žemėlapio — negalima prisijungti", "You do not have this map — cannot join");
        p("(hostas)", "(host)");
        p("pasiruošę ", "ready ");
        p("pasiruošęs", "ready");
        p("AKTYVUS", "ACTIVE");
        p("įdiegtas", "installed");
        p("talpykloje", "in repository");
        p("Originalus AI (aiscript)", "Original AI (aiscript)");
        p("Terran — Rebel Yell (I epizodas)", "Terran — Rebel Yell (Episode I)");
        p("Zerg — Overmind (II epizodas)", "Zerg — Overmind (Episode II)");
        p("Protoss — The Fall (III epizodas)", "Protoss — The Fall (Episode III)");
        p("Triggerių pėdsakas į logą", "Trigger trace to the log");
        p("AI skriptų pėdsakas į logą", "AI script trace to the log");
        p("Praneša, kuriuos aiscript opcodes skriptai realiai pasiekia, bet variklis dar nevykdo.",
          "Reports which aiscript opcodes the scripts actually reach but the engine does not run yet.");
        p("Kampanijų diagnostikai: registracija ir sąlygų reikšmės į openbw-log.txt.",
          "Campaign diagnostics: registration and condition values into openbw-log.txt.");

        // --- MPQ import / setup gate ---
        p("Importuoti MPQ failus", "Import MPQ files");
        // open1161HD Faze 6 settings redesign.
        p("Pasirinkti SC:R aplanką", "Select SC:R folder");
        p("Grafika (HD):", "Graphics (HD):");
        p("Švytintys efektai (emissive)", "Emissive glow");
        p("SC:R vienetų savišvytėjimas — ginklų blyksniai, psi, skydai, warp.",
          "SC:R unit self-glow — weapon flashes, psi, shields, warp.");
        p("Minkšti šešėliai", "Soft shadows");
        p("Švelnesni, permatomesni vienetų šešėliai (vietoj kietų juodų).",
          "Softer, more transparent unit shadows (instead of hard black).");
        p("Švytėjimo aureolė (bloom)", "Bloom (glow halo)");
        p("Vienetų šešėlių švelnumas. 0 = klasikinis kietas juodas; didesnis — šviesesnis.",
          "Unit shadow softness. 0 = classic hard black; higher = lighter.");
        p("GPU švytėjimo aureolės stiprumas aplink ryškias vietas. 0 = išjungta.",
          "GPU glow-halo strength around bright areas. 0 = off.");
        // open1161HD Faze 7+: sound submixes
        p("Garso efektai (SFX)", "Sound effects (SFX)");
        p("Mūšio, judesio ir aplinkos garsai", "Combat, movement and ambient sounds");
        p("Vienetų balsai", "Unit voices");
        p("Patvirtinimai ir atsakymai („taip, pone\")", "Acknowledgements and responses (\"yes sir\")");
        p("Sąsajos garsai", "Interface sounds");
        p("Pranešimai, mygtukai ir misijų balsai", "Notices, buttons and mission voice lines");
        p("Balsų dažnis", "Voice frequency");
        p("Kaip dažnai vienetai atsako pažymėjus (100 = kaip originale)",
          "How often units answer when selected (100 = original)");
        // open1161HD Faze 7+: interface controls
        p("Rodyti FPS", "Show FPS");
        p("Kadrai per sekundę viršutiniame kairiajame kampe.", "Frames per second in the top-left corner.");
        p("Rodyti APM", "Show APM");
        p("Veiksmai per minutę (actions per minute) po laikrodžiu.", "Actions per minute, below the clock.");
        p("Visada rodyti sveikatos juostas", "Always show health bars");
        p("Sveikatos juostos po VISAIS vienetais, ne tik pažeistais ar pažymėtais.",
          "Health bars under ALL units, not just damaged or selected ones.");
        p("Kameros greitis", "Camera speed");
        p("Krašto ir klaviatūros slinkimo greitis (100 = įprastas).",
          "Edge and keyboard scroll speed (100 = normal).");
        p("Atidaryti nustatymus", "Open settings");
        p("Kaip supakuoti ir talpinti modą", "How to package and host a mod");
        p("Modų talpykla", "Mod repository");
        p("Modų žemėlapiai", "Mod maps");
        p("Ne SC:R šaknis?", "Not the SC:R root?");
        p("Nepavyko atidaryti aplankų parinkiklio", "Could not open the folder picker");
        p("Nepavyko nustatyti aplanko kelio", "Could not resolve the folder path");
        p("Reikia „Visų failų prieigos“", "All-files access required");
        p("SC:R aplankas nustatytas (CASC įjungtas)", "SC:R folder set (CASC enabled)");
        p("Virš mineralų ir dujų rodomas likutis.", "Shown above minerals and gas.");
        p("SC:R rasta — HD asset'ai įjungti.", "SC:R found — HD assets enabled.");
        p("Atstatyta numatyta.", "Default restored.");
        p("SC:R aplankas nepasirinktas — tik SD.", "No SC:R folder selected — SD only.");
        p("HD2 rekomenduojama. FULL HD reikia galingos planšetės.", "HD2 recommended. FULL HD needs a powerful tablet.");
        p("HD2 ir FULL HD reikia StarCraft: Remastered failų (Failai).", "HD2 and FULL HD need the StarCraft: Remastered files (Files).");
        p("Su 1.16.1 failais — tik klasikinis. Kiti atsirakina su StarCraft: Remastered.", "With the 1.16.1 files — classic only. The others unlock with StarCraft: Remastered.");
        p("SD — klasikinė 8-bit grafika (be SC:R). HD2 — HD, pusės raiškos "
                + "(rekomenduojama). FULL HD — pilna HD raiška (reikia SC:R + galingos planšetės).",
          "SD — classic 8-bit graphics (no SC:R). HD2 — HD at half resolution "
                + "(recommended). FULL HD — full HD resolution (needs SC:R + a strong tablet).");
        p("Pasirinkti MPQ failus", "Choose MPQ files");
        p("Pasirinkti žaidimo aplanką", "Choose the game folder");
        p("arba failus", "or files");
        p("Importuojami MPQ failai", "Importing MPQ files");
        p("Importuojami žemėlapiai", "Importing maps");
        p("Importuojami botai", "Importing bots");
        p("Importuojami modai", "Importing mods");
        p("Importuojami replay failai", "Importing replays");
        p("Pasirinkti aplanką", "Choose folder");
        p("MPQ failų nerasta", "No MPQ files found");
        p("Šiame aplanke nėra StarCraft 1.16.1 MPQ failų. Pasirink aplanką, kuriame yra StarDat.mpq, BrooDat.mpq ir Patch_rt.mpq (nebūtina: StarCraft.mpq, BroodWar.mpq).",
          "This folder has no StarCraft 1.16.1 MPQ files. Choose the folder that holds StarDat.mpq, BrooDat.mpq and Patch_rt.mpq (optional: StarCraft.mpq, BroodWar.mpq).");
        p("Trūksta MPQ: ", "Missing MPQ: ");
        p("tai ne Windows programos failas.", "not a Windows program file.");
        p("MPQ failai rasti", "MPQ files found");
        p("Būtini failai", "Required files");
        p("Papildomi failai (kampanijoms ir muzikai)", "Optional files (campaigns and music)");
        p("Be jo kampanijos ir muzika neveiks", "Without it campaigns and music will not work");
        p("Šiai programai reikia TAVO turimos StarCraft: Brood War 1.16.1 kopijos ",
          "This app needs YOUR OWN copy of StarCraft: Brood War 1.16.1's ");
        p("duomenų failų. Jie nėra platinami su programa ir nėra parsisiunčiami — "
          + "juos importuoji pats iš savo įdiegto žaidimo.",
          "data files. They are not distributed with the app and are not downloaded - "
          + "you import them yourself from your installed game.");
        p("Failai tikrinami importuojant: MPQ parašas ir dydis. ",
          "Files are checked on import: MPQ signature and size. ");
        p("Remastered (CASC) formato failai netinka — reikia būtent 1.16.1.",
          "Remastered (CASC) files will not do - it must be 1.16.1.");
        p("Pirma importuokite MPQ failus.", "Import the MPQ files first.");
        p("Importuota su pastabomis", "Imported with warnings");
        p("Kopijuojama:\n", "Copying:\n");
        p("Nukopijuota failų: ", "Files copied: ");

        // --- strings built by concatenation, wrapped in a second pass ---
        p("    Pergalės  Z ", "    Wins  Z ");
        p("Be AI (tuščias, testavimui)", "No AI (empty, for testing)");
        p("  (tu)", "  (you)");
        p("(nėra modų — importuok .zip arba nustatyk talpyklos adresą)",
          "(no mods - import a .zip or set a repository address)");
        p("(nėra aprašymo)", "(no description)");
        p("Importuoti", "Imported");
        p("Aukštyn", "Up One Level");
        p("Žemėlapių nėra — importuokite .scm / .scx failus", "No maps — import .scm / .scx files");
        p("Klasikiniai (SC) — 2–4 žaidėjų", "Classic (SC) - 2-4 players");
        p("Klasikiniai (SC) — 5–8 žaidėjų", "Classic (SC) - 5-8 players");
        p("(nėra %d+ žaidėjų žemėlapių — importuokite arba mažinkite žaidėjų skaičių)",
          "(no maps for %d+ players — import some or lower the player count)");
        p("StarCraft", "StarCraft");
        p("Brood War", "Brood War");
        p("Pilna", "Full");
        p("Pusė", "Half");
        p("Trečdalis", "Third");
        p("MPQ failai rasti. Muzikai papildomai importuokite StarCraft.mpq ir BroodWar.mpq (CD archyvai).",
          "MPQ files found. For music, also import StarCraft.mpq and BroodWar.mpq (the CD archives).");

        // --- score screen ---
        p("MISIJA ĮVYKDYTA", "MISSION ACCOMPLISHED");
        p("MISIJA NEPAVYKO", "MISSION FAILED");
        p("Žaidėjas", "Player");
        p("Unitai", "Units");
        p("Pastatai", "Structures");
        p("Sunaikinta", "Destroyed");
        p("Prarasta", "Lost");
        p("Mineralai", "Minerals");
        p("Dujos", "Gas");
        p("Taškai", "Score");
        p("Tu", "You");
        p("Kompiuteris", "Computer");
        p("Misijų sąrašas", "Mission list");
        // --- 1.0.27 UMS lobby ---
        p("Žemėlapio slotai (Use Map Settings)", "Map slots (Use Map Settings)");
        p("Šiam žemėlapiui reikia naujesnės žaidimo versijos: jo scenarijus čia neveiks.", "This map needs a newer game version: its script will not run here.");
        p("Slotas", "Slot");
        p("Žaidėjo slotas", "Player slot");
        p("Žemėlapio kompiuteris", "Map computer");
        p("Uždaryta", "Closed");
        p("Iš naujo", "Restart");
        p("Epizodas įveiktas", "Episode complete");
        p("Išsaugoti replay", "Save replay");
        p("Išsaugota: ", "Saved: ");
        p("Nepavyko išsaugoti replay.", "Could not save the replay.");
        // v0.88.x translation-completeness pass (discrete user-facing strings).
        p("Lėtas", "Slow");
        p("Lėtesnis", "Slower");
        p("Normalus", "Normal");
        p("Greitas", "Fast");
        p("Greitesnis", "Faster");
        p("Greičiausias", "Fastest");
        p("Pasirinkite žemėlapį.", "Select a map.");
        p("Žemėlapis nerastas.", "Map not found.");
        p("Reikia naujesnio žaidimo", "A newer game is needed");
        p("Šis žemėlapis sukurtas naujesnei žaidimo versijai (išplėstinio profilio versija", "This map was made for a newer version of the game (extended profile version");
        p("Šiam žemėlapiui reikia galimybės, kurios ši žaidimo versija dar neturi:", "This map needs a feature that this version of the game does not have yet:");
        p("Šis žemėlapis išsaugotas naujesniu išplėstinio profilio formatu, kurio ši žaidimo versija neskaito.", "This map was saved in a newer extended profile format that this version of the game cannot read.");
        p("Atnaujinkite žaidimą, kad jį žaistumėte.", "Update the game to play it.");
        p("Žemėlapio aprašas sugadintas", "The map description is damaged");
        p("Šio žemėlapio išplėstinio profilio aprašas sugadintas arba neperskaitomas, todėl žemėlapio paleisti negalima.", "This map's extended profile description is damaged or unreadable, so the map cannot be started.");
        p("Išsaugokite žemėlapį redaktoriuje iš naujo.", "Save the map again in the editor.");
        p("Išplėstinis profilis", "Extended profile");
        p("Trūksta reikalingų modų", "Required mods are missing");
        p("Šiam modui reikia modų, kurių nėra įdiegtų:", "This mod needs mods that are not installed:");
        p("Bus įjungti reikalingi modai:", "These required mods will be turned on:");
        p("Bus išjungti nesuderinami modai:", "These conflicting mods will be turned off:");
        p("Bus išjungti nuo jų priklausantys modai:", "These mods depend on them and will be turned off:");
        p("reikalauja modų", "needs mods");
        p("nesuderinamas", "conflicts");
        p("reikia", "needs");
        p("nesuderinamas su", "conflicts with");
        p("Modų rinkinys netinkamas", "The mod set cannot start");
        p("Pataisykite modų puslapyje.", "Fix it on the Mods page.");
        p("Reikalauja", "Requires");
        p("Nesuderinamas su", "Conflicts with");
        p("Importuoti kampaniją", "Import Campaign");
        p("Importuojamos kampanijos", "Importing campaigns");
        p("Pašalinti kampaniją", "Remove campaign");
        p("Pašalinti kampaniją?", "Remove the campaign?");
        p("Kampanijos failai ir jos progresas bus ištrinti. Išsaugoti žaidimai lieka, bet juos įkelti pavyks tik vėl importavus šią kampaniją.",
          "The campaign's files and its progress will be deleted. Saved games stay, but they load only after you import this campaign again.");
        p("Importuota kampanija", "Imported campaign");
        p("Reikia naujesnio open1161HD", "Needs a newer open1161HD");
        p("Reikia modo %s", "Needs mod %s");
        p("Sunkumas", "Difficulty");
        p("rasę nustato žemėlapis", "race set by the map");
        p("Pilkas rases nustato žemėlapis — jų pakeisti negalima.", "The map sets the greyed-out races; they cannot be changed.");
        p("žemėlapio nustatymai", "map settings");
        p("Šiame žemėlapyje tik viena žaidėjo vieta — LAN žaidimui reikia bent dviejų.", "This map has only one player slot; a LAN game needs at least two.");
        p("rasę nustato misija", "race set by the mission");
        p("bet kuri rasė", "any race");
        p("Šios kampanijos misijos nebėra.", "This campaign mission is no longer installed.");
        p("Nauji tipai", "New types");
        p("Vienetai, pastatai, herojai ir gebėjimai žaidžiami (statyti — darbininko „MODS“ puslapyje; gebėjimai — vieneto „ABILITIES“ puslapyje; herojus kyla lygiais už nužudymus).", "Units, buildings, heroes and abilities are playable (build from the worker's MODS page; abilities on the unit's ABILITIES page; a hero levels up from kills).");
        p("REPLAY tabe pasirinkite replay failą.", "Select a replay file in the REPLAY tab.");
        p("Multiplayer: naudokite Create (Sukurti lobby) arba Join (pasirinkite hostą).",
          "Multiplayer: use Create (host a lobby) or Join (pick a host).");
        p("KAMPANIJA tabe pasirinkite misiją.", "Select a mission in the CAMPAIGN tab.");
        p("Įveskite host IP.", "Enter the host IP.");
        p("(nė vienas modas neatitinka filtro)", "(no mod matches the filter)");
        p("FULL HD buvo per lėtas šiam įrenginiui — grafika perjungta į HD2.",
          "FULL HD was too slow for this device — graphics switched to HD2.");
        // --- i18n coverage pass (tools/i18n_scan.py): SCBW2 QoL + save/misc ---
        p("SCBW2 (QoL namų taisyklės):", "SCBW2 (QoL house rules):");
        p("Group rally — visiems pažymėtiems pastatams", "Group rally — to all selected buildings");
        p("MBS — gamyba iš visų pažymėtų pastatų", "MBS — produce from all selected buildings");
        p("Auto-worker — automatiškai gamina darbininkus", "Auto-worker — auto-produces workers");
        p("Smart-cast — burtą meta tik geriausios energijos casteris", "Smart-cast — only the best-energy caster casts");
        p("Enhanced unit selection — >12 unitų (iki 72), 1/2/3 sub-kortelės", "Enhanced unit selection — >12 units (up to 72), 1/2/3 sub-cards");
        p("Kelių pastatų žymėjimas (sim) — pastatai vienoje selekcijoje", "Multi-building select (sim) — buildings share one selection");
        p("IŠSAUGOTI", "SAVE");
        p("Išsaugoti žaidimai", "Saved games");
        p("(nėra išsaugotų žaidimų)", "(no saved games)");
        p("Tęsti žaidimą?", "Resume game?");
        p("AI", "AI");
        p("Player", "Player");
        p("kadrų", "frames");
        p("kontrolinė suma nesutampa", "checksum mismatch");
        p("Įtaisyti botai:", "Bundled bots:");
        // concatenated settings-description fragments (keep trailing space / \n so the
        // pieces still join after translation)
        p("SD — klasikinė 8-bit grafika (be SC:R). HD2 — HD, pusės raiškos ",
          "SD — classic 8-bit graphics (no SC:R). HD2 — HD, half-resolution ");
        p("Nuspalvina Unit Display ekipuotės ikonas pilkai virš bet kokio ikonų pako. ",
          "Tints the Unit Display equipment icons grey over any icon pack. ");
        p("Adresas ir raktas lieka tik šiame įrenginyje. Įvesk vieną kartą — ",
          "The address and key stay only on this device. Enter once — ");
        p("Geriausias kosmoso RTS.\n", "The best space RTS.\n");
        p("SC:R duomenys skaitomi vietoje iš tavo aplanko (dešimtys GB, ",
          "SC:R data is read in place from your folder (tens of GB, ");
        p("Aplanke\n", "In folder\n");
        p("\nnerasta „.build.info“ ir „data/data“. ",
          "\n'.build.info' and 'data/data' not found. ");
        p("Jos veiks su visomis šios programos teisėmis. ",
          "They will run with all of this app's permissions. ");

        // --- i18n audit 2026-08-11: strings that were shown untranslated (LT) to
        // English users because they had no EN_MAP entry. Keys match the S.t() calls
        // exactly, including trailing spaces / \n. ---
        p("Bakstelėjimas = komanda", "Tap to command");
        p("Pelės mygtukai", "Mouse buttons");
        p("Klasikinis: kairysis žymi, dešinysis duoda komandą (laikant — komandų ratas, tempiant — kamera). Kaip pirštas: kairysis veikia kaip pirštas, dešiniuoju tempiama kamera. Vidurinis mygtukas tempia kamerą, ratukas keičia mastelį.",
          "Classic: left selects, right commands (hold for the command wheel, drag to move the camera). As a finger: left works like a finger, right drags the camera. The middle button drags the camera, the wheel zooms.");
        p("Kaip pirštas", "As a finger");
        p("Kaip pelė veikia lietimo režime. Kaip pirštas — kairysis mygtukas yra pirštas (bakstelėti, laikyti, tempti), dešiniuoju tempiama kamera. Klasikinis — kairysis tik žymi (spustelėjimas, dvigubas spustelėjimas, rėmelis); dešinysis: spustelėjimas — komanda į tą vietą, laikymas — komandų ratas, tempimas — kamera. Sukeisti — kaip Klasikinis, tik kairysis ir dešinysis sukeisti vietomis (kairiarankiams). Visada: vidurinis mygtukas tempia kamerą, ratukas keičia mastelį.",
          "How the mouse works in touch mode. As a finger: the left button is a finger (tap, hold, drag), the right button drags the camera. Classic: left only selects (click, double click, box); right: a click orders to that spot, a hold opens the command wheel, a drag moves the camera. Swapped: like Classic with left and right exchanged (left-handed). Always: the middle button drags the camera, the wheel zooms.");
        // --- keyboard + mouse mode ---
        p("Įvesties režimas", "Input mode");
        p("Nieko", "Nothing");
        p("Žymėti (laikant — rėmelis)", "Select (hold: box)");
        p("Komanda į žymeklio vietą", "Command at the cursor");
        p("Ataka", "Attack");
        p("Į laisvą grupę", "Into a free group");
        p("Kita bazė", "Next base");
        p("Ankstesnė grupė (du kartus — kamera)", "Previous group (twice: camera)");
        p("Kita grupė (du kartus — kamera)", "Next group (twice: camera)");
        p("Kamera į pažymėtus", "Camera to the selection");
        p("Visa armija", "Whole army");
        p("Tikslus žymeklis (laikant)", "Precise cursor (hold)");
        p("Į paskutinį įspėjimą", "Last alert");
        p("Komandų ratas (laikant)", "Command wheel (hold)");
        p("Komandų kortelė pulto mygtukais (laikant)", "Command card on the pad buttons (hold)");
        p("Kairės lazdelės paspaudimas", "Left stick press");
        p("Dešinės lazdelės paspaudimas", "Right stick press");
        p("Kairysis petys", "Left bumper");
        p("Dešinysis petys", "Right bumper");
        p("Kryžmė aukštyn", "D-pad up");
        p("Kryžmė žemyn", "D-pad down");
        p("Kryžmė kairėn", "D-pad left");
        p("Kryžmė dešinėn", "D-pad right");
        p("Kairysis gaidukas", "Left trigger");
        p("Dešinysis gaidukas", "Right trigger");
        p("Bent vienas mygtukas turi žymėti.", "At least one button must select.");
        p("Kairė lazdelė — žymeklis, dešinė — kamera (ar rato kryptis). Mygtuko veiksmą pasirink iš sąrašo. Laikant kortelės gaiduką: LB / L3 — kitas / ankstesnis pogrupis.", "Left stick: cursor, right stick: camera (or the wheel direction). Pick each button's action from the list. Holding the card trigger: LB / L3 = next / previous subgroup.");
        p("Pulto mygtukai atstatyti.", "Controller buttons reset.");
        p("Mygtukai", "Buttons");
        p("Kryžmė, meniu ir gaidukai", "D-pad, menu and triggers");
        p("Pultas", "Controller");
        p("Pulto mygtukai", "Controller buttons");
        p("Žymeklio lazdelės greitis (100 = įprastas).", "Cursor stick speed (100 = normal).");
        p("Klaviatūra + pelė: kairysis žymi (ir rėmeliu), dešinysis duoda komandą, kamera — ekrano kraštu ir klavišais, klavišai komandoms ir grupėms. Pultas: lazdelės — žymeklis ir kamera, mygtukų veiksmai renkami iš sąrašo; lietimas veikia ir toliau. LAN žaidėjams prie vardo rodoma klaviatūros žymė.", "Keyboard + mouse: left selects (also with a box), right gives the command, the camera moves at the screen edge and with keys, keys for commands and groups. Controller: the sticks move the cursor and the camera, button actions are picked from a list; touch keeps working. LAN players see a keyboard flag by the name.");
        p("Klaviatūra + pelė: kairysis žymi (ir rėmeliu), dešinysis duoda komandą, kamera — ekrano kraštu ir klavišais, klavišai komandoms ir grupėms. LAN žaidėjams prie vardo rodoma klaviatūros žymė.",
          "Keyboard + mouse: left selects (and box-selects), right commands, the camera follows the screen edge and the keys, hotkeys for commands and groups. LAN players see a keyboard flag next to your name.");
        p("Lietimas", "Touch");
        p("Klaviatūra + pelė", "Keyboard + mouse");
        p("Kamera ekrano kraštu", "Screen-edge scrolling");
        p("Klaviatūra + pelė: pelė prie ekrano krašto slenka kamerą.", "Keyboard + mouse: the pointer at a screen edge moves the camera.");
        p("Klavišai ir pelės mygtukai", "Keys and mouse buttons");
        p("Shift + komanda — į eilę; Ctrl + grupė — priskirti, Shift + grupė — pridėti, du kartus — kamera į grupę; Ctrl + kameros vieta — įsiminti.",
          "Shift + an order queues it; Ctrl + a group assigns, Shift + a group adds, twice moves the camera to it; Ctrl + a camera location stores it.");
        p("Tinklelis", "Grid");
        p("Tinklelis — 3×3 kortelė pagal klavišų vietą (Q W E / A S D / Z X C). Klasikinis — kiekviena komanda turi savo raidę kaip originale (M — Marine, A — Attack); jas galima perkelti kortelėje žemiau.",
          "Grid — the 3×3 card by key position (Q W E / A S D / Z X C). Classic — every command has its own letter as in the original (M — Marine, A — Attack); move them in the card below.");
        p("Kortelei reikia žaidimo failų (StarDat.mpq).", "The card needs the game files (StarDat.mpq).");
        p("Zergai", "Zerg");
        p("Terranai", "Terran");
        p("Protosai", "Protoss");
        p("Komandos", "Commands");
        p("Pažangūs pastatai", "Advanced buildings");
        p("Bakstelėkite mygtuką ir paspauskite naują klavišą — komanda persikels visiems vienetams, kurie ją turi. Ilgas paspaudimas grąžina originalią raidę.",
          "Tap a button and press a new key — the command moves for every unit that has it. A long press puts the original letter back.");
        p("be klavišo", "no key");
        p("originaliai", "originally");
        p("suveiks pirmasis", "the first one fires");
        p("taip pat", "is also");
        p("kol pažymėtas šis vienetas, pirmenybė komandai", "the command wins while this unit is selected");
        p("Atšaukimo klavišas keičiamas eilutėje „Atšaukti“.", "The cancel key is set in the “Cancel” row.");
        p("Ši komanda originale neturi klavišo.", "This command has no key in the original.");
        p("Paspauskite klavišą.", "Press a key.");
        p("Čia tinka tik klavišas.", "Only a key fits here.");
        p("Atstatyti numatytus", "Reset to defaults");
        p("Klavišai atstatyti.", "Keys reset.");
        p("Jau naudojama: ", "Already used by: ");
        p("Spustelėkite pelės mygtuku žemiau esančiame lauke.", "Click a mouse button in the field below.");
        p("Paspauskite klavišą arba spustelėkite pelės mygtuku žemiau esančiame lauke.", "Press a key, or click a mouse button in the field below.");
        p("Čia tinka tik pelės mygtukas.", "Only a mouse button fits here.");
        p("Šio klavišo priskirti negalima.", "This key cannot be bound.");
        p("Žaidžia klaviatūra ir pele", "Keyboard and mouse player");
        p("Jūs kuriate LAN lobby", "You are hosting a LAN lobby");
        p("Jūs esate LAN lobby", "You are in a LAN lobby");
        p("Kol esate LAN lobby, kito žaidimo pradėti negalima. Grįžkite į lobby arba jį palikite.",
          "Another game cannot start while you are in a LAN lobby. Go back to the lobby or leave it.");
        p("Palikti lobby ir pradėti", "Leave the lobby and start");
        p("Grįžti į lobby", "Back to the lobby");
        p("Atstatyti visus", "Reset all");
        p("Atstatyti numatytą", "Reset to default");
        p("Pelė", "Mouse");
        p("Kamera", "Camera");
        p("Komandų kortelė", "Command card");
        p("Grupės", "Groups");
        p("Kameros vietos", "Camera locations");
        p("Žymėjimas", "Select");
        p("Komanda", "Command");
        p("Kameros tempimas", "Camera drag");
        p("Kamera aukštyn", "Camera up");
        p("Kamera žemyn", "Camera down");
        p("Kamera kairėn", "Camera left");
        p("Kamera dešinėn", "Camera right");
        p("Komandos langelis", "Command slot");
        p("Meniu", "Menu");
        p("Pokalbis", "Chat");
        p("Į paskutinį pavojų", "Last alert");
        p("Laisvas darbininkas", "Idle worker");
        p("Kariuomenė", "Army");
        p("Centruoti į pažymėtus", "Center on selection");
        p("Priartinti", "Zoom in");
        p("Atitolinti", "Zoom out");
        p("Kitas pogrupis", "Next subgroup");
        p("Ankstesnis pogrupis", "Previous subgroup");
        p("Grupė", "Group");
        p("Kameros vieta", "Camera location");
        p("Kairysis pelės", "Left mouse");
        p("Vidurinis pelės", "Middle mouse");
        p("Dešinysis pelės", "Right mouse");
        p("Pelės atgal", "Mouse back");
        p("Pelės pirmyn", "Mouse forward");
        p("Pelės %d", "Mouse %d");
        p("Tarpas", "Space");
        p("Sukeisti", "Swapped");
        p("Pažymėjus vienetus, bakstelėjimas žemėje/priešą duoda komandą (be ilgo paspaudimo). Savo vieneto bakstelėjimas vis tiek pažymi.",
          "With units selected, a tap on the ground/an enemy issues an order (no long-press). Tapping your own unit still selects it.");
        p("LAN sklandumas (interpoliacija)", "LAN smoothing (interpolation)");
        p("Tinklo žaidime sklandžiai interpoliuoja vienetų judesį tarp lockstep kadrų (mažina joinerio trūkčiojimą). Tik tinklo žaidimams; grynai vizualu.",
          "In a network game, smoothly interpolates unit motion between lockstep frames (reduces joiner stutter). Network games only; purely visual.");
        p("Vieno žaidėjo", "Single player");
        p("Spalva", "Colour");
        p("Kampanija", "Campaign");
        // phone icon rail: short labels
        p("Vienas", "Single");
        // 2026-11-06 i18n audit: literals that bypassed the table
        p("Tu neturi parsisiuntęs šio žemėlapio: ", "You do not have this map: ");
        p(". Importuok jį arba pridėk MPQ.", ". Import it or add the MPQ.");
        p("Failai bus ištrinti iš įrenginio.", "Its files will be deleted from the device.");
        p("Pašalinta: ", "Removed: ");
        p("Nustatyk talpyklos adresą (mygtukas žemiau).", "Set the repository address (button below).");
        p("Gaunamas talpyklos sąrašas…", "Fetching the repository list…");
        p("Talpykla: %s.", "Repository: %s.");
        p("Netinkamas talpyklos įrašas.", "Invalid repository entry.");
        p("tuščias zip", "empty zip");
        p("Nepavyko įdiegti: ", "Install failed: ");
        p("UMS scenarijai (mini-žaidimai)", "UMS scenarios (mini-games)");
        p("GitHub užklausų limitas viršytas, pabandykite vėliau", "GitHub request limit reached, try again later");
        p("Mokymai — Boot Camp", "Tutorial — Boot Camp");
        p("Mokymai", "Tutorial");
        p("Epizodas", "Episode");
        p("Išsaug.", "Saves");
        p("Dabartinė misija", "Current mission");
        p("Misijos aprašymas", "Mission description");
        p("PRADĖTI MISIJĄ", "START MISSION");
        p("Pakartoti misiją", "Repeat mission");
        p("Įveikta", "Completed");
        p("Prieinama", "Available");
        p("užimta", "taken");
        p("Auto-worker — automatiškai gamina darbininkus (tik SP)",
          "Auto-worker — automatically produces workers (SP only)");
        p("Ryškumo filtras (Sharpen)", "Sharpen filter");
        p("Ryškumo filtro stiprumas", "Sharpen strength");
        // SCBW2 chip labels (LT display; EN keeps the SC2 terms)
        p("Grupinis rally", "Group rally");
        p(">12 pažymėjimas", ">12 selection");
        p("Auto-darbininkai", "Auto-worker");
        p("EUD žemėlapiai", "EUD maps");
        p("EUD žemėlapiai — atmintis kaip SC:R (eudplib žemėlapiams)", "EUD maps — memory as in SC:R (for eudplib maps)");
        p("žemėlapiai", "maps");
        p("ikonos", "icons");
        p("animacijos", "animations");
        p("sąsaja", "UI");
        p("plytelės", "tileset");
        p("duomenys", "data");
        p("botai", "bots");
        p("LAN lobby (hostas)", "LAN Lobby (Host)");
        p("LAN lobby", "LAN Lobby");
        p("LAN LOBBY", "LAN LOBBY");
        // v1.0.24 updater
        p("Tikrinami atnaujinimai…", "Checking for updates…");
        p("Nepavyko patikrinti atnaujinimų: ", "Could not check for updates: ");
        p("Naujausia versija jau įdiegta: ", "You have the latest version: ");
        p("release'e nėra APK", "the release has no APK");
        p("Nauja: ", "New: ");
        p("Ši kopija pasirašyta kitu raktu (kūrimo versija) — Android jos neatnaujins; reikės ištrinti ir įdiegti iš naujo.", "This copy is signed with a different key (a development build) — Android will not update it; it has to be uninstalled and installed again.");
        p("Yra atnaujinimas", "Update available");
        p("Vėliau", "Later");
        p("Praleisti šią versiją", "Skip this version");
        p("Reikia leidimo", "Permission needed");
        p("Kad galėtų įdiegti atnaujinimą, programai reikia leidimo diegti programas. Įjunk jį kitame lange ir grįžk — atsisiuntimas prasidės pats.", "To install the update the app needs permission to install apps. Turn it on in the next screen and come back — the download starts by itself.");
        p("Atsisiunčiamas atnaujinimas", "Downloading the update");
        p("atšaukta", "cancelled");
        p("failas nepilnas", "the file is incomplete");
        p("Atsisiųsti nepavyko: ", "Download failed: ");
        p("Įdiegti nepavyko: ", "Install failed: ");
        p("Įdiegta kopija pasirašyta kitu raktu. Ištrink programą ir įdiek atsisiųstą APK iš naujo (MPQ/CASC reikės importuoti dar kartą).", "The installed copy is signed with a different key. Uninstall the app and install the downloaded APK again (MPQ/CASC must be imported again).");
        p("Diegimas atšauktas.", "Installation cancelled.");
        // v1.0.26 updater: resumable download, signer check, release page
        p("Atnaujinimas jau atsisiunčiamas.", "The update is already downloading.");
        // v1.0.28 race / colour pickers
        p("Rasė", "Race");
        p("Raudona", "Red");
        p("Mėlyna", "Blue");
        p("Žalsvai mėlyna", "Teal");
        p("Violetinė", "Purple");
        p("Oranžinė", "Orange");
        p("Ruda", "Brown");
        p("Balta", "White");
        p("Geltona", "Yellow");
        p("Žalia", "Green");
        p("Šviesiai geltona", "Pale Yellow");
        p("Smėlio", "Tan");
        p("Dangaus mėlyna", "Azure");
        p("Šviesiai žalia", "Pale Green");
        p("Melsvai pilka", "Blue Grey");
        p("Žydra", "Cyan");
        // v1.0.28 updater panels
        p("Įdiegta", "Installed");
        p("Nauja", "New");
        p("Kas naujo", "What's new");
        p("Jungiamasi…", "Connecting…");
        p("Atsisiunčiama", "Downloading");
        p("Tęsiama nuo %s", "Resuming from %s");
        p("liko %s", "%s left");
        p("jau atsisiųsta", "already downloaded");
        p("Šiame leidime nėra APK — atsisiųsk jį iš leidimo puslapio.", "This release has no APK — download it from the release page.");
        p("Atidaryti leidimo puslapį", "Open the release page");
        p("Nepavyko atidaryti puslapio: ", "Could not open the page: ");
        p("nepavyko sukurti aplanko", "could not create the folder");
        p("nepavyko pakeisti seno failo", "could not replace the old file");
        p("nepavyko išsaugoti failo", "could not keep the file");
        p("Atsisiųsti nepavyko", "Download failed");
        p("Bandyti dar kartą", "Try again");
        p("Atnaujinti vietoje negalima", "Cannot update in place");
        p("Įdiegta kopija pasirašyta kitu raktu nei leidimas (pvz., kūrimo versija). Android jos neatnaujins: ištrink programą ir įdiek APK iš leidimo puslapio (MPQ/CASC reikės importuoti dar kartą).",
          "The installed copy is signed with a different key than the release (for example a development build). Android will not update it: uninstall the app and install the APK from the release page (MPQ/CASC must be imported again).");
        p("Atnaujinimas atsisiųstas. Kad galėtų jį įdiegti, programai reikia leidimo diegti programas. Įjunk jį kitame lange ir grįžk — diegimas prasidės pats.",
          "The update is downloaded. To install it the app needs permission to install apps. Turn it on in the next screen and come back — the installation starts by itself.");
        p("Diegimas atšauktas. Atsisiųstas failas liko — „Tikrinti dabar“ įdiegs jį be naujo atsisiuntimo.",
          "Installation cancelled. The downloaded file is kept — \"Check now\" installs it without downloading again.");
        p("Autorius", "Author");
        p("Originalus projektas:", "Original project at");
        p("Atidaryti", "Open");
        p("Neoficiali versija — pasirašyta ne autoriaus raktu. Originalas:", "Unofficial build — not signed with the author's key. Original:");
        p("Tikrinti atnaujinimus", "Check for updates");
        p("Paleidus launcherį klausia GitHub, ar išleista nauja versija.", "When the launcher starts, asks GitHub whether a new version is out.");
        p("Ši kūrimo versija automatiškai netikrina.", "This development build does not check automatically.");
        p("Atnaujinimai", "Updates");
        p("Tikrinti dabar", "Check now");
        p("Nepavyko prisijungti prie hosto (", "Could not connect to the host (");
        p("Kiek stipriai ryškinti. Per stipriai — atsiranda triukšmas ir aureolės aplink kraštus.",
          "Sharpen strength. Too high adds noise and halos around edges.");
        p("GPU ryškinimas — HD2 grafika atrodo aštriau be FULL HD kainos. Auto: įjungta ",
          "GPU sharpen — HD2 graphics look crisper without the FULL HD cost. Auto: on ");
        p("Kinematinis atspalvis", "Cinematic color grade");
        p("Švelnus spalvų koregavimas (kontrastas, sodrumas, šiluma) — kino atspalvis. 0 = išjungta.",
          "Gentle color grade (contrast, saturation, warmth) — cinematic tint. 0 = off.");
        p("Vaizdo įrašų titrai", "Cinematic subtitles");
        p("Angliški titrai kampanijų vaizdo įrašuose, iš StarCraft: Remastered failų.",
          "English subtitles in the campaign cinematics, from the StarCraft: Remastered files.");
        p("Originali", "Original");
        p("Kampanijų kalba", "Campaign language");
        p("Misijų tekstai iš jūsų SC:R failų.", "Mission texts from your SC:R files.");
        p("Misijų tekstai iš jūsų SC:R failų. Kitas kalbas įdiekite Battle.net programoje, tada perkelkite SC:R failus iš naujo.",
          "Mission texts from your SC:R files. Install other languages in the Battle.net app, then copy the SC:R files again.");
        p("Kalbos atsiras paleidus žaidimą su SC:R failais.", "The languages appear after a game has run with the SC:R files.");
        p("Kampanijų balsai ta pačia kalba", "Campaign speech in the same language");
        p("Misijų ir vienetų balsai pasirinkta kampanijos kalba.", "Mission lines and unit voices in the chosen campaign language.");
        p("Animuotas vanduo", "Animated water");
        p("Vanduo raibuliuoja ir blizga kaip SC:R. Tik HD2 ir FULL HD.",
          "Water ripples and glints as in SC:R. HD2 and FULL HD only.");
        p("HD augmenija", "HD foliage");
        p("Akmenys, kaulai, įtrūkimai ir žolė ant reljefo. Tik HD2 ir FULL HD.",
          "Rocks, bones, cracks and grass on the terrain. HD2 and FULL HD only.");
        p("Reljefo apšvietimas", "Terrain relief lighting");
        p("Reljefas gauna šviesą ir blyksnius. Tik HD2 ir FULL HD.",
          "The terrain gets light and glints. HD2 and FULL HD only.");
        p("SC:R žaidimo šriftas", "SC:R in-game font");
        p("HUD tekstas SC:R šriftu. Tik HD; išdėstymas nekinta.", "HUD text in the SC:R font. HD only; the layout stays the same.");
        p("Dinaminės šviesos", "Dynamic lights");
        p("Dinaminių šviesų ryškumas ir spindulys.", "Dynamic light brightness and radius.");
        p("Šviesų stiprumas", "Light strength");
        p("Kryptinis saulės šešėlis", "Directional sun shadow");
        p("Šešėlio ilgis", "Shadow length");
        p("Kiek stipriai pakreipti/pailginti kryptinį šešėlį. 0 = beveik kaip keptas.",
          "How much to slant/lengthen the directional shadow. 0 = almost baked in.");
        p("Pastatai/vienetai meta kryptinį šešėlį (pakreiptas silueto projektavimas) ",
          "Buildings/units cast a directional shadow (slanted silhouette projection) ");
        p("Burtai, ginklų ugnis ir sprogimai apšviečia aplinką (SC:R švytėjimo sluoksnis). ",
          "Spells, weapon fire and explosions light the surroundings (SC:R glow layer). ");
        p("KAIP PASILEISTI SAVO MODŲ SĄRAŠĄ IŠ SAVO GIT\n",
          "HOW TO LOAD YOUR OWN MOD LIST FROM YOUR GIT\n");
        // --- v1.0.27: game controller ---
        p("Žaidimų pultas", "Game controller");
        p("Prijungtas pultas: kairė lazdelė — žymeklis, dešinė — kamera. A žymi (laikant — rėmelis), B — komanda, X — ataka, Y — į laisvą grupę, R3 — stop, Back — atšaukti, Start — meniu. RT laikant — komandų ratas (dešine lazdele pasirink, atleisk). LT laikant — komandų kortelė pulto mygtukais. Kryžmė ←/→ — grupės (du kartus — kamera), ↑ — į pažymėtus, ↓ — visa armija. LB — laisvas darbininkas, RB — bazės, L3 laikant — tikslus žymeklis.",
                "A connected controller: left stick moves the cursor, right stick the camera. A selects (hold for a box), B orders, X attacks, Y puts the selection into a free group, R3 stops, Back cancels, Start opens the menu. Hold RT for the command wheel (aim with the right stick, let go). Hold LT to press the command card with the pad buttons. D-pad left/right steps through groups (twice centres the camera), up centres on the selection, down selects the army. LB finds an idle worker, RB cycles bases, hold L3 for a precise cursor.");
        p("Lazdelių mirties zona", "Stick dead zone");
        p("Kiek palenkti lazdelę, kol ji pradeda veikti (18 = įprasta; didink, jei žymeklis slenka pats).", "How far a stick must tilt before it acts (18 = normal; raise it if the cursor drifts on its own).");
        p("Sukeisti lazdeles", "Swap sticks");
        p("Dešinė lazdelė — žymeklis, kairė — kamera ir ratas.", "Right stick moves the cursor, left one the camera and the wheel.");
        p("Pulto žymeklio greitis", "Controller cursor speed");
        p("Kairės lazdelės žymeklio greitis (100 = įprastas).", "Left-stick cursor speed (100 = normal).");
        // --- v1.0.27: import from ZIP / 7z / RAR archives ---
        p("Atšaukta.", "Cancelled.");
        p("Skaitomas archyvas:\n", "Reading archive:\n");
        p("Išskleidžiama:\n", "Extracting:\n");
        p("Iš archyvo", "From archive");
        p("Tinka ir ZIP / 7z / RAR archyvas (taip pat padalytas RAR) — MPQ failai ir SC:R aplankas išskleidžiami automatiškai.",
          "A ZIP / 7z / RAR archive works too (split RAR included) — the MPQ files and the SC:R folder are unpacked automatically.");
        p("RAR / 7z biblioteka neįkelta.", "the RAR / 7z library did not load.");
        p("SC:R aplankas archyve nepilnas (trūksta „data/data“ arba „.build.info“).",
          "the SC:R folder in the archive is incomplete (no “data/data” or “.build.info”).");
        p("archyvas apsaugotas slaptažodžiu — tokie nepalaikomi.", "the archive is password-protected — not supported.");
        p("archyvas pažeistas arba neatsisiųstas iki galo.", "the archive is damaged or not fully downloaded.");
        p("archyve nerasta nei StarCraft 1.16.1 MPQ failų, nei SC:R aplanko.",
          "no StarCraft 1.16.1 MPQ files and no SC:R folder in the archive.");
        p("archyve yra SC:R „Data“ aplankas, bet nėra „.build.info“. Pasirink ir „.build.info“ failą kartu su archyvu.",
          "the archive has an SC:R “Data” folder but no “.build.info”. Pick the “.build.info” file together with the archive.");
        p("archyvo žodynas per didelis šiam įrenginiui (> 256 MB). Perpakuok mažesniu žodynu arba ZIP.",
          "the archive's dictionary is too large for this device (> 256 MB). Repack it with a smaller dictionary or as ZIP.");
        p("importas nepavyko: ", "import failed: ");
        p("nepakanka vietos: reikia %s, laisva %s.", "not enough space: needs %s, %s free.");
        p("nepalaikomas glaudinimo būdas arba archyvas apsaugotas slaptažodžiu.",
          "unsupported compression method, or the archive is password-protected.");
        p("nepavyko atidaryti", "could not open");
        p("nepavyko atidaryti archyvo.", "could not open the archive.");
        p("nepavyko perrašyti %s", "could not replace %s");
        p("nepavyko pervadinti %s", "could not rename %s");
        p("nepavyko įrašyti (ar pakanka vietos?).", "could not write (is there enough space?).");
        p("per mažai atminties archyvui išskleisti.", "not enough memory to unpack the archive.");
        p("praleista failų su netinkamais vardais: ", "files skipped for unsafe names: ");
        p("trūksta archyvo dalies. Pasirink visas dalis (.partN.rar arba .rar + .r00…).",
          "a part of the archive is missing. Pick every part (.partN.rar, or .rar + .r00…).");
        p("trūksta pirmosios archyvo dalies (.part1.rar arba .rar).", "the first part of the archive is missing (.part1.rar or .rar).");
        p("trūksta tarpinės archyvo dalies — pasirink visas dalis.", "a middle part of the archive is missing — pick every part.");
        p("ši archyvo dalis pasirinkta du kartus.", "this part of the archive was picked twice.");
    }
}
