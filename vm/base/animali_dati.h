/* What the app "Animali" says. Facts checked on 2026-12-30 against:
   Smithsonian National Zoo (ostrich, meerkat, giant anteater, sloths, green anaconda), Natural History Museum London (blue whale, Tyrannosaurus,
   Triceratops, Stegosaurus, Brachiosaurus, Velociraptor, pterosaurs), American Museum of Natural History (Pteranodon, Velociraptor), NOAA Fisheries
   (sea turtles, loggerhead, killer whale, whales and dolphins), San Diego Zoo library (giraffe, elephant, zebra, jaguar, toucan, polar bear), PBS Nature
   (lion, giraffe, meerkat, toucan), WWF (lion, blue whale, narwhal, walrus), SeaWorld (walrus, leopard seal), ASOC (leopard seal), IFAW (polar bear),
   National Geographic (emperor penguin, anteater), Florida Museum (clownfish), Smithsonian Ocean (white shark), Countryfile (octopus), Lab Animal/Nature
   (bottlenose dolphin), UC Davis (zebra stripes), Zoo New England and National Aquarium (blue frog), Mammal Society (red squirrel), NWF, Missouri
   Conservation and animalfunfacts.net (fox, eagle owl), Focus Junior (hedgehog, white shark), waldwissen.net (red deer), Rivista di Agraria and Parchi
   Lazio (Apennine bear), Guinness World Records (tongue of the blue whale), Frontiers in Ecology 2015, 00148 (what jaguars eat).
   Sources differ on weights: only animals whose weights are far apart are compared, and kg = 0 leaves an animal out. */
enum { SAVANA, BOSCO, MARE, GHIACCI, AMAZZONIA, DINOSAURI, NHAB };
enum { ERBA = 1, CARNE = 2, PESCE = 4, INSETTI = 8, FRUTTA = 16, MOLLUSCHI = 32 };
enum { STAND, WALK, PEEK, SWIM, RISE };
enum { NAN_ = 36, NFACT = 3, NFOOD = 6 };
#define B(h) (1 << (h))

typedef struct {
    const char *file, *name, *with, *clue;      /* with: the name with its article */
    const char *fact[NFACT][2];
    const char *size, *eat;
    int food, also;                             /* what it eats most (0: not asked), and what else it eats */
    int kg;
    float m; int tall;                          /* metres of the drawing, along its height or its width */
    int notin;                                  /* places that would be half right in "Dove vivo?" */
    int x, y, h, move, range, cover;            /* in the landscape: middle, feet, height, how it moves, what hides it (-1 nothing) */
} Animal;

static const struct { const char *file, *name, *in, *ask; } HAB[NHAB] = {
    {"savana", "Savana", "nella savana", "Chi vive nella savana?"}, {"bosco", "Bosco", "nel bosco", "Chi vive nel bosco?"}, {"mare", "Mare", "nel mare", "Chi vive nel mare?"},
    {"ghiacci", "Ghiacci", "tra i ghiacci", "Chi vive tra i ghiacci?"}, {"amazzonia", "Amazzonia", "in Amazzonia", "Chi vive in Amazzonia?"}, {"dinosauri", "Tempo dei dinosauri", "al tempo dei dinosauri", "Chi viveva al tempo dei dinosauri?"}};
static const struct { const char *file, *name, *ask; int bit; } FOOD[NFOOD] = {
    {"erba", "Erba e foglie", "Chi mangia erba o foglie?", ERBA}, {"carne", "Carne", "Chi va a caccia di altri animali?", CARNE}, {"pesce", "Pesce", "Chi mangia soprattutto pesce?", PESCE},
    {"insetti", "Insetti", "Chi mangia soprattutto insetti?", INSETTI}, {"frutta", "Frutta e semi", "Chi mangia soprattutto frutta o semi?", FRUTTA}, {"molluschi", "Frutti di mare", "Chi mangia gamberetti, granchi o conchiglie?", MOLLUSCHI}};
static const char *COVER[] = {"erba", "termitaio", "cespuglio", "scoglio", "anemone", "foglie", "felci"};
enum { NCOVER = 7 };

static const Animal A[NAN_] = {
    /* ---- savana */
    {"leone", "Leone", "Il leone", "Ha una grande criniera.",
     {{"Che voce!", "Il suo ruggito si sente fino a 8 chilometri di distanza."}, {"Dormiglione", "Dorme e riposa fino a 20 ore al giorno."}, {"In famiglia", "Vive in un gruppo che si chiama branco. A caccia vanno spesso le leonesse."}},
     "Alto più di un metro", "Il leone caccia zebre e altri erbivori.", CARNE, 0, 190, 1.3f, 1, 0, 1050, 334, 150, STAND, 0, 0},
    {"elefante", "Elefante africano", "L’elefante", "Ha un naso lunghissimo.",
     {{"Il più pesante", "È l’animale di terra più pesante: un maschio pesa circa 6 tonnellate."}, {"Senza ossa", "Nella proboscide non c’è nemmeno un osso: è tutta muscoli."}, {"Orecchie fresche", "Quando ha caldo sventola le orecchie, e il sangue si rinfresca."}},
     "Alto 3 metri", "L’elefante mangia erba, foglie e rami.", ERBA, FRUTTA, 6000, 3.3f, 1, 0, 300, 292, 200, WALK, 70, -1},
    {"giraffa", "Giraffa", "La giraffa", "Guarda in alto, vicino alle foglie.",
     {{"La più alta", "È l’animale più alto del mondo: arriva a più di 5 metri."}, {"Un collo speciale", "Nel collo ha solo 7 ossa, come te. Le sue però sono lunghissime!"}, {"Che lingua!", "La lingua è scura e lunga circa 50 centimetri."}},
     "Alta 5 metri", "La giraffa mangia le foglie degli alberi.", ERBA, FRUTTA, 1100, 5.2f, 1, 0, 660, 276, 246, STAND, 0, -1},
    {"zebra", "Zebra", "La zebra", "Cerca il pigiama a righe.",
     {{"Righe uniche", "Ogni zebra ha righe diverse, come le tue impronte digitali."}, {"Via le mosche!", "Le righe confondono i tafani: non riescono ad atterrare bene."}, {"Subito in piedi", "Un piccolo appena nato corre già dopo un’ora."}},
     "Alta un metro e 30 alla spalla", "La zebra mangia soprattutto erba.", ERBA, 0, 300, 2.0f, 1, 0, 1330, 286, 138, WALK, 130, -1},
    {"struzzo", "Struzzo", "Lo struzzo", "È un uccello, ma corre soltanto.",
     {{"L’uccello più grande", "Pesa più di 100 chili. Non vola, ma corre fino a 70 chilometri all’ora."}, {"Uova giganti", "Un suo uovo pesa come circa 24 uova di gallina."}, {"Non è vero!", "Non nasconde la testa nella sabbia: la abbassa per girare le uova nel nido."}},
     "Alto 2 metri e mezzo", "Lo struzzo mangia soprattutto piante.", ERBA, INSETTI | CARNE | FRUTTA, 120, 2.6f, 1, 0, 900, 250, 120, WALK, 90, -1},
    {"suricato", "Suricato", "Il suricato", "Spunta da una tana e fa la guardia.",
     {{"La sentinella", "Mentre gli altri mangiano, uno sta in piedi e controlla se c’è pericolo."}, {"Occhiali da sole", "Le macchie scure intorno agli occhi lo aiutano contro il sole."}, {"Che coraggio!", "Mangia insetti, ragni e perfino scorpioni."}},
     "Lungo 30 centimetri, più la coda", "Il suricato scava e mangia insetti.", INSETTI, CARNE | FRUTTA, 0, .32f, 1, 0, 118, 330, 104, PEEK, 0, 1},
    /* ---- bosco */
    {"volpe", "Volpe", "La volpe", "Ha il pelo rosso e si nasconde dietro un cespuglio.",
     {{"Orecchie super", "Sente i topolini che si muovono sotto terra."}, {"Una coda coperta", "Quando fa freddo si avvolge nella coda, come in una coperta."}, {"In equilibrio", "La coda la aiuta anche a stare in equilibrio quando salta."}},
     "Lunga 70 centimetri, più la coda", "La volpe caccia soprattutto topolini.", CARNE, FRUTTA | INSETTI | PESCE, 7, .7f, 1, B(GHIACCI), 520, 340, 128, PEEK, 0, 2},
    {"cervo", "Cervo", "Il cervo", "Porta dei rami sulla testa!",
     {{"Corna nuove", "Le corna del maschio cadono ogni anno, e poi ricrescono."}, {"Il bramito", "In autunno i maschi fanno un verso fortissimo, che si chiama bramito."}, {"Piccoli a macchie", "I cerbiatti nascono con tante macchie chiare sul pelo."}},
     "Alto più di un metro alla spalla", "Il cervo mangia erba e foglie.", ERBA, FRUTTA, 190, 2.3f, 1, 0, 830, 286, 186, WALK, 70, -1},
    {"orso", "Orso bruno", "L’orso bruno", "È grande e sta vicino a una grotta.",
     {{"Il sonno d’inverno", "Passa gran parte dell’inverno a dormire nella tana."}, {"Nasce piccolissimo", "Alla nascita un cucciolo pesa meno di mezzo chilo."}, {"Goloso", "Mangia di tutto, ma soprattutto piante, bacche e frutta."}},
     "Alto circa un metro alla spalla", "", 0, 63, 200, 1.2f, 1, B(GHIACCI), 1330, 318, 160, WALK, 40, -1},
    {"gufo", "Gufo reale", "Il gufo reale", "Ha due grandi occhi arancioni. Guarda sui rami.",
     {{"Gira la testa!", "I suoi occhi non si muovono. Così gira la testa quasi tutta indietro."}, {"Silenzioso", "Le sue piume hanno i bordi morbidi: vola senza fare rumore."}, {"Finte orecchie", "Quei ciuffi sulla testa sono piume, non orecchie."}},
     "Alto 65 centimetri", "Il gufo reale caccia topi e altri animaletti.", CARNE, PESCE | INSETTI, 3, .7f, 1, 0, 1080, 176, 104, STAND, 0, -1},
    {"riccio", "Riccio", "Il riccio", "Piccolo e pieno di aculei.",
     {{"Quanti aculei!", "Ha circa 5.000 aculei sulla schiena."}, {"Una palla", "Se ha paura si chiude a palla: così nessuno lo tocca."}, {"Il letargo", "In inverno dorme per mesi in un nido riparato."}},
     "Lungo 25 centimetri", "Il riccio mangia soprattutto insetti.", INSETTI, CARNE | FRUTTA, 1, .26f, 0, 0, 170, 346, 66, WALK, 90, -1},
    {"scoiattolo", "Scoiattolo rosso", "Lo scoiattolo", "Tiene una ghianda, su un ramo.",
     {{"Pianta gli alberi", "Nasconde semi e nocciole. Quelli che dimentica possono diventare alberi!"}, {"La coda", "È lunga quasi come il corpo, e serve per l’equilibrio."}, {"Leggero", "Pesa circa 300 grammi, come tre tavolette di cioccolato."}},
     "Lungo 20 centimetri, più la coda", "Lo scoiattolo mangia nocciole, pinoli e altri semi.", FRUTTA, ERBA | INSETTI | CARNE, 0, .27f, 1, 0, 318, 150, 92, STAND, 0, -1},
    /* ---- mare */
    {"balena", "Balenottera azzurra", "La balenottera azzurra", "È enorme e spruzza.",
     {{"Il record", "È l’animale più grande mai esistito: più pesante dei dinosauri."}, {"Che lingua!", "Solo la lingua pesa circa 4 tonnellate, come un elefante."}, {"Mangia gamberetti", "Mangia krill, dei gamberetti minuscoli: più di 3 tonnellate al giorno."}},
     "Lunga 25 metri", "La balenottera mangia krill, cioè gamberetti minuscoli.", MOLLUSCHI, PESCE, 120000, 25, 0, B(GHIACCI), 1240, 236, 168, SWIM, 150, -1},
    {"squalo", "Squalo bianco", "Lo squalo bianco", "Attento ai suoi denti!",
     {{"Tantissimi denti", "Ha circa 300 denti, messi in più file."}, {"Senza ossa", "Il suo scheletro è di cartilagine, come la punta del tuo naso."}, {"Che fiuto!", "Sente una goccia di sangue in tantissima acqua."}},
     "Lungo 4 o 5 metri", "Lo squalo bianco mangia pesci e foche.", PESCE, CARNE | MOLLUSCHI, 1100, 4.6f, 0, B(GHIACCI), 580, 262, 118, SWIM, 150, -1},
    {"delfino", "Delfino", "Il delfino", "Salta e fischia, vicino alla superficie.",
     {{"Non è un pesce", "È un mammifero: deve salire a respirare aria, come te."}, {"Un nome fischiato", "Ogni delfino ha un fischio tutto suo, come un nome."}, {"Dorme a metà", "Metà del suo cervello dorme, l’altra metà resta sveglia."}},
     "Lungo 3 metri", "Il delfino mangia soprattutto pesci.", PESCE, MOLLUSCHI, 300, 3, 0, B(GHIACCI), 230, 170, 104, SWIM, 120, -1},
    {"polpo", "Polpo", "Il polpo", "Ha otto braccia e sta dietro uno scoglio.",
     {{"Tre cuori", "Ha tre cuori e il sangue blu."}, {"Passa ovunque", "Il suo corpo è molle: si infila in fessure strettissime."}, {"Cambia colore", "Può cambiare colore per nascondersi."}},
     "Lungo fino a un metro", "Il polpo va matto per i granchi.", MOLLUSCHI, PESCE | CARNE, 5, 1, 0, 0, 800, 330, 108, PEEK, 0, 3},
    {"tartaruga", "Tartaruga marina", "La tartaruga marina", "Nuota con la sua casa.",
     {{"Sempre fuori", "Non può ritirare la testa dentro il guscio."}, {"Maschio o femmina?", "Lo decide la sabbia: se è calda nascono più femmine."}, {"Torna a casa", "Da grande la femmina torna a fare le uova vicino a dove è nata."}},
     "Lunga circa un metro", "La tartaruga comune mangia granchi e conchiglie.", MOLLUSCHI, PESCE | ERBA, 110, 1.1f, 0, 0, 930, 150, 92, SWIM, 80, -1},
    {"pagliaccio", "Pesce pagliaccio", "Il pesce pagliaccio", "Vive tra i tentacoli di un anemone.",
     {{"Una casa che punge", "Vive tra gli anemoni. Una crema sulla pelle lo protegge dalle punture."}, {"Papà premuroso", "È il papà che cura le uova e le ventila con le pinne."}, {"Tutti maschi", "Nascono tutti maschi. Poi il più grande del gruppo diventa femmina."}},
     "Lungo 10 centimetri", "", 0, 63, 0, .1f, 0, 0, 1455, 296, 62, PEEK, 0, 4},
    /* ---- ghiacci */
    {"orsopolare", "Orso polare", "L’orso polare", "È bianco come la neve.",
     {{"Pelle nera", "Sotto il pelo la sua pelle è nera!"}, {"Che naso!", "Sente l’odore del cibo fino a un chilometro di distanza."}, {"Solo al Nord", "Vive nell’Artide. Non incontra mai i pinguini, che vivono al Sud."}},
     "Lungo 2 metri e mezzo", "L’orso polare caccia soprattutto le foche.", CARNE, PESCE | ERBA | FRUTTA | MOLLUSCHI, 500, 2.5f, 0, B(MARE), 180, 250, 130, WALK, 70, -1},
    {"tricheco", "Tricheco", "Il tricheco", "Ha due denti lunghissimi e i baffi.",
     {{"Denti da scalatore", "Pianta le zanne nel ghiaccio per uscire dall’acqua."}, {"Baffi utili", "Ha almeno 400 baffi: con loro trova le conchiglie sul fondo."}, {"Zanne lunghe", "Le sue zanne possono arrivare a un metro."}},
     "Lungo 3 metri", "Il tricheco cerca le conchiglie sul fondo del mare.", MOLLUSCHI, PESCE | CARNE, 1200, 3, 0, B(MARE), 530, 252, 132, STAND, 0, -1},
    {"narvalo", "Narvalo", "Il narvalo", "L’unicorno del mare: guarda nell’acqua.",
     {{"Non è un corno", "Quello che sembra un corno è un dente, lungo fino a 3 metri."}, {"Dente sensibile", "Dentro il dente ci sono milioni di nervi: serve a sentire."}, {"Va a fondo", "Si immerge fino a circa 1.500 metri di profondità."}},
     "Lungo 4 metri, senza il dente", "Il narvalo mangia soprattutto pesci.", PESCE, MOLLUSCHI, 1300, 6, 0, B(MARE), 360, 344, 96, RISE, 50, -1},
    {"pinguino", "Pinguino imperatore", "Il pinguino imperatore", "Un uccello che non vola, ma nuota benissimo.",
     {{"Papà eroe", "Il papà tiene l’uovo sui piedi per due mesi, al freddo, senza mangiare."}, {"Tutti vicini", "Per scaldarsi si stringono in gruppo e fanno a turno per stare in mezzo."}, {"Gran tuffatore", "Si immerge a più di 500 metri: nessun uccello va più a fondo."}},
     "Alto un metro e 10", "Il pinguino mangia pesci, calamari e krill.", PESCE, MOLLUSCHI, 35, 1.15f, 1, B(MARE), 930, 250, 124, STAND, 0, -1},
    {"focaleopardo", "Foca leopardo", "La foca leopardo", "Ha le macchie, ma non è un felino.",
     {{"Due menù", "Caccia pinguini, ma mangia anche tantissimo krill."}, {"Denti a colino", "Con i denti filtra l’acqua e trattiene il krill."}, {"Solo al Sud", "Vive nei mari intorno all’Antartide."}},
     "Lunga 3 metri", "", 0, 63, 350, 3.2f, 0, B(MARE), 1250, 252, 92, STAND, 0, -1},
    {"orca", "Orca", "L’orca", "Bianca e nera: spunta dall’acqua.",
     {{"È un delfino!", "L’orca è il delfino più grande del mondo."}, {"La lingua di casa", "Ogni famiglia di orche ha i suoi versi, e i piccoli li imparano."}, {"Dappertutto", "Vive in tutti gli oceani, ma soprattutto dove l’acqua è fredda."}},
     "Lunga 7 metri", "L’orca mangia pesci, e a volte foche.", PESCE, CARNE | MOLLUSCHI, 5000, 7, 0, B(MARE), 1420, 350, 122, RISE, 60, -1},
    /* ---- Amazzonia */
    {"giaguaro", "Giaguaro", "Il giaguaro", "Un gatto gigante, nascosto tra le foglie.",
     {{"Un gattone", "È il felino più grande d’America."}, {"Ama l’acqua", "Nuota benissimo e nei fiumi caccia pesci e caimani."}, {"Macchie speciali", "Le sue macchie sono anelli, e molti hanno un puntino in mezzo."}},
     "Lungo un metro e mezzo, più la coda", "Il giaguaro caccia tanti animali diversi.", CARNE, PESCE, 80, 2, 0, B(SAVANA), 1360, 330, 144, PEEK, 0, 5},
    {"tucano", "Tucano", "Il tucano", "Il suo becco è coloratissimo.",
     {{"Becco leggero", "Il becco è enorme ma leggero: dentro è quasi vuoto."}, {"Un termosifone", "Quando ha caldo, manda il calore fuori dal becco."}, {"Dorme piegato", "Per dormire infila il becco sotto l’ala e piega la coda sulla testa."}},
     "Lungo 55 centimetri", "Il tucano mangia soprattutto frutta.", FRUTTA, INSETTI | CARNE | PESCE, 0, .5f, 1, 0, 850, 166, 118, STAND, 0, -1},
    {"bradipo", "Bradipo", "Il bradipo", "Sta appeso e non ha nessuna fretta.",
     {{"Lentissimo", "È uno degli animali più lenti del mondo."}, {"Pelo verde", "Nel suo pelo crescono delle alghe: così si confonde tra le foglie."}, {"Una volta a settimana", "Scende dall’albero circa una volta a settimana… per fare la cacca!"}},
     "Lungo 60 centimetri", "Il bradipo mangia soprattutto foglie.", ERBA, FRUTTA | INSETTI | CARNE, 5, 1.05f, 0, 0, 270, 188, 142, STAND, 0, -1},
    {"anaconda", "Anaconda verde", "L’anaconda", "Lunga e verde, vicino al fiume.",
     {{"Il più pesante", "È il serpente più pesante del mondo."}, {"Niente veleno", "Non è velenosa: stringe la preda con il corpo."}, {"Niente uova", "I piccoli nascono già vivi, anche 20 o 40 alla volta."}},
     "Lunga 5 metri, ma può crescere di più", "L’anaconda caccia animali che vanno a bere al fiume.", CARNE, PESCE, 60, 1.4f, 0, 0, 1110, 344, 124, STAND, 0, -1},
    {"formichiere", "Formichiere gigante", "Il formichiere", "Il suo naso non finisce più!",
     {{"Una lingua velocissima", "La lingua è lunga 60 centimetri ed entra ed esce 150 volte al minuto."}, {"Niente denti", "Non ha nemmeno un dente: ingoia le formiche intere."}, {"Unghie al sicuro", "Cammina sulle nocche per non rovinare i grandi artigli."}},
     "Lungo 2 metri con la coda", "Il formichiere mangia formiche e termiti.", INSETTI, FRUTTA, 35, 2.1f, 0, B(SAVANA), 590, 334, 122, WALK, 70, -1},
    {"rana", "Rana freccia blu", "La rana freccia", "Piccola, blu e velenosa.",
     {{"Non toccare!", "La sua pelle è velenosa. Il colore avvisa tutti: stai lontano!"}, {"Veleno dal cibo", "Il veleno viene dagli insetti che mangia. Negli acquari non è velenosa."}, {"Papà taxi", "Il papà porta i girini fino all’acqua."}},
     "Lunga 5 centimetri", "La rana freccia mangia formiche e altri insetti.", INSETTI, 0, 0, .05f, 0, 0, 100, 340, 72, STAND, 0, -1},
    /* ---- tempo dei dinosauri */
    {"brachiosauro", "Brachiosauro", "Il brachiosauro", "Il suo collo arriva in cima agli alberi.",
     {{"Un gigante", "Era lungo 22 metri e pesava più di 40 tonnellate."}, {"Zampe diverse", "Le zampe davanti erano più lunghe di quelle dietro."}, {"Niente masticare", "Strappava le foglie e le ingoiava intere."}},
     "Lungo 22 metri", "Il brachiosauro mangiava le foglie degli alberi alti.", ERBA, FRUTTA, 40000, 22, 0, 0, 230, 312, 290, STAND, 0, -1},
    {"stegosauro", "Stegosauro", "Lo stegosauro", "Ha grandi placche sulla schiena.",
     {{"Testa piccola", "Era lungo 9 metri, ma il suo cervello era grande come una prugna."}, {"Coda con le punte", "Con le punte della coda si difendeva dai predatori."}, {"Molto prima", "È vissuto così tanto prima del tirannosauro che non si sono mai visti!"}},
     "Lungo 9 metri", "Lo stegosauro mangiava piante basse.", ERBA, FRUTTA, 0, 9, 0, 0, 590, 338, 150, WALK, 50, -1},
    {"velociraptor", "Velociraptor", "Il velociraptor", "Ha le piume, ma non vola. È tra le felci.",
     {{"Con le piume", "Aveva le piume anche sulle braccia, ma non poteva volare."}, {"Piccolo", "Nei film è enorme. Quello vero era grande come un tacchino!"}, {"L’artiglio", "Su ogni piede aveva un artiglio curvo, più lungo di 6 centimetri."}},
     "Lungo quasi 2 metri con la coda", "Il velociraptor cacciava piccoli animali.", CARNE, 0, 15, 1.9f, 0, 0, 1160, 346, 118, PEEK, 0, 6},
    {"tirannosauro", "Tirannosauro", "Il tirannosauro", "Bocca enorme, braccia corte.",
     {{"Che morso!", "Aveva il morso più forte di tutti gli animali di terra."}, {"Denti enormi", "Aveva 60 denti, lunghi fino a 20 centimetri."}, {"Braccia corte", "Le sue braccia erano piccolissime: gli scienziati discutono ancora a che servivano."}},
     "Lungo 12 metri", "Il tirannosauro mangiava altri dinosauri.", CARNE, 0, 7000, 12, 0, 0, 1430, 326, 226, STAND, 0, -1},
    {"triceratopo", "Triceratopo", "Il triceratopo", "Conta le corna: sono tre.",
     {{"Tre corna", "Il suo nome vuol dire: faccia con tre corna."}, {"Un becco", "Aveva un becco come un pappagallo, per tagliare le piante dure."}, {"Forte e fortunato", "Un fossile ha un corno morso da un tirannosauro. Poi il corno guarì!"}},
     "Lungo 9 metri", "Il triceratopo mangiava piante basse e dure.", ERBA, FRUTTA, 9000, 9, 0, 0, 950, 330, 158, WALK, 40, -1},
    {"pteranodonte", "Pteranodonte", "Lo pteranodonte", "Guarda in cielo!",
     {{"Non è un dinosauro", "Era un rettile volante, un cugino dei dinosauri."}, {"Ali enormi", "Le sue ali aperte misuravano 6 metri, come un’auto lunga."}, {"Senza denti", "Pescava con il becco: non aveva nemmeno un dente."}},
     "Sei metri con le ali aperte", "Lo pteranodonte pescava nel mare.", PESCE, 0, 0, 6, 0, B(MARE), 1240, 124, 92, SWIM, 140, -1},
};

/* the tracks of the game "Impronte": who left them, and who must not be among the wrong answers because the tracks look alike */
static const struct { int who; const char *why; int not1, not2; } TRACK[] = {
    {0, "Quattro dita e niente unghie: il leone le tiene nascoste.", 24, 6}, {1, "Un’impronta grande e rotonda: è l’elefante.", 30, 34}, {3, "Uno zoccolo solo per ogni zampa: è la zebra.", 7, 2},
    {4, "Solo due dita, una grande e una piccola: è lo struzzo.", 33, 32}, {6, "Quattro dita con le unghie: è la volpe.", 0, 24}, {7, "Uno zoccolo diviso in due: è il cervo.", 2, 3},
    {8, "Cinque dita e unghie lunghe: è l’orso.", 18, 28}, {9, "Due dita avanti e due indietro: è il gufo.", 25, 21}, {11, "Quattro zampe vicine a ogni salto: è lo scoiattolo.", 10, 29},
    {16, "Le pinne spingono sulla sabbia: è la tartaruga marina.", 22, 19}, {21, "Tre dita unite dalla pelle, per nuotare: è il pinguino.", 9, 25}, {33, "Tre dita enormi con gli artigli: è il tirannosauro.", 32, 4}};
enum { NTRACK = (int)(sizeof TRACK / sizeof *TRACK) };

/* who eats whom, from the first eaten. 100 + n: something that is not one of the 36 animals */
static const struct { const char *file, *name; } THING[] = {{"c_erba", "Erba"}, {"c_foglie", "Foglie"}, {"c_nocciole", "Nocciole"}, {"c_alghe", "Alghe"}, {"c_krill", "Krill"}, {"c_pesce", "Pesce"}, {"c_formiche", "Formiche"}, {"c_topo", "Topolino"}, {"c_lombrico", "Lombrico"}};
enum { NTHING = 9, NCHAIN = 15, NSHORT = 7 };          /* the first NSHORT have three links, the others four */
static const struct { int n, who[4]; const char *say; } CHAIN[NCHAIN] = {
    {3, {100, 3, 0}, "La zebra mangia l’erba. Il leone mangia la zebra."},
    {3, {102, 11, 9}, "Lo scoiattolo mangia le nocciole. Il gufo reale mangia lo scoiattolo."},
    {3, {100, 107, 6}, "Il topolino mangia l’erba. La volpe mangia il topolino."},
    {3, {103, 104, 12}, "Il krill mangia le alghe. La balenottera mangia il krill."},
    {3, {101, 34, 33}, "Il triceratopo mangiava le foglie. Il tirannosauro mangiava il triceratopo."},
    {3, {101, 106, 28}, "Le formiche mangiano le foglie. Il formichiere mangia le formiche."},
    {3, {108, 10, 9}, "Il riccio mangia il lombrico. Il gufo reale a volte caccia il riccio."},
    {4, {104, 105, 21, 22}, "Il pesce mangia il krill, il pinguino il pesce, la foca leopardo il pinguino."},
    {4, {101, 106, 28, 24}, "Le formiche mangiano le foglie, il formichiere le formiche, il giaguaro il formichiere."},
    {4, {103, 104, 105, 14}, "Il krill mangia le alghe, il pesce il krill, il delfino il pesce."},
    {4, {101, 108, 10, 9}, "Il lombrico mangia le foglie morte, il riccio il lombrico, il gufo reale il riccio."},
    {4, {104, 105, 14, 23}, "Il pesce mangia il krill, il delfino il pesce, e certe orche i delfini."},
    {4, {104, 105, 21, 23}, "Il pesce mangia il krill, il pinguino il pesce, e a volte l’orca il pinguino."},
    {4, {103, 104, 21, 22}, "Il krill mangia le alghe, il pinguino anche il krill, la foca leopardo il pinguino."},
    {4, {103, 104, 105, 20}, "Il krill mangia le alghe, il pesce il krill, il narvalo il pesce."}};
/* chains that begin with a living plant, and with a last animal nobody hunts (Difficile) */
static const int ROLE[] = {0, 1, 2, 3, 4, 5, 8, 9, 13, 14};
enum { NROLE = 10 };
/* animals whose skin alone is enough to know them */
static const int SKIN[] = {2, 3, 24, 16, 17, 10, 29, 9, 27, 31};
enum { NSKIN = 10 };
