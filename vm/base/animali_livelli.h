/* What the games of "Animali" ask on the levels Medio, Difficile and Esperto. Facts checked on 2026-12-30, besides the sources of animali_dati.h:
   Wikipedia (blue poison dart frog, meerkat, orca, brown-throated sloth, European hedgehog, ocellaris clownfish, emperor penguin, Brachiosaurus,
   Velociraptor, Pteranodon, loggerhead, digitigrade, hindgut fermentation), WWF (Pantanal), NAMMCO (narwhal), National Geographic Education (energy flow
   and the 10 percent rule), US National Park Service (famous dinosaurs), Smithsonian National Zoo (giant anteater), southafrica.co.za (zebra). */
enum { FACILE, MEDIO, DIFFICILE, ESPERTO, NLEV };
static const char *LNAME[NLEV] = {"Facile", "Medio", "Difficile", "Esperto"};

enum { MAMMIFERO, UCCELLO, RETTILE, ANFIBIO, PESCI, MOLLUSCO, NCLASS };
static const char *CLASS[NCLASS] = {"Mammifero", "Uccello", "Rettile", "Anfibio", "Pesce", "Mollusco"};
static const char *CLASSWHY[NCLASS] = {"è un mammifero: i piccoli bevono il latte della mamma.", "è un uccello: ha le piume e il becco.", "è un rettile: ha la pelle con le squame.",
    "è un anfibio: da piccolo respira nell’acqua, da grande anche fuori.", "è un pesce: respira con le branchie e nuota con le pinne.", "è un mollusco, come la seppia e la lumaca: non ha ossa."};
enum { ERBIVORO, CARNIVORO, ONNIVORO, INSETTIVORO, NDIET };
static const char *DIET[NDIET] = {"Erbivoro", "Carnivoro", "Onnivoro", "Insettivoro"};
static const char *DIETWHY[NDIET] = {"è erbivoro: mangia piante.", "è carnivoro: mangia altri animali.", "è onnivoro: mangia piante e animali.", "è insettivoro: mangia soprattutto insetti."};
static const char *DIETWAS[NDIET] = {"era erbivoro: mangiava piante.", "era carnivoro: mangiava altri animali.", "era onnivoro: mangiava piante e animali.", "era insettivoro: mangiava insetti."};
enum { AFRICA, EUROPA, ASIA, NORDAMERICA, SUDAMERICA, ANTARTIDE, ARTIDE, NCONT };
static const char *CONT[NCONT] = {"Africa", "Europa", "Asia", "America del Nord", "America del Sud", "Antartide", "Artide"};
static const char *INCONT[NCONT] = {"in Africa", "in Europa", "in Asia", "nell’America del Nord", "nell’America del Sud", "in Antartide", "nell’Artide, intorno al Polo Nord"};

/* group; diet (-1: not asked); continent (-1: not asked) and those that would be half right; the fact that says who it is (-1: none); the
   scientific name (NULL: it gives the answer away, or there is more than one) */
static const struct { int cls, diet, cont, half, clue; const char *sci; } MORE[NAN_] = {
    {MAMMIFERO, CARNIVORO, AFRICA, B(ASIA), 2, "Panthera leo"}, {MAMMIFERO, ERBIVORO, AFRICA, 0, 2, "Loxodonta africana"}, {MAMMIFERO, ERBIVORO, AFRICA, 0, 1, NULL},
    {MAMMIFERO, ERBIVORO, AFRICA, 0, 1, "Equus quagga"}, {UCCELLO, -1, AFRICA, 0, 1, "Struthio camelus"}, {MAMMIFERO, INSETTIVORO, AFRICA, 0, 0, NULL},
    {MAMMIFERO, -1, -1, 0, 0, "Vulpes vulpes"}, {MAMMIFERO, ERBIVORO, -1, 0, 1, "Cervus elaphus"}, {MAMMIFERO, ONNIVORO, -1, 0, 1, "Ursus arctos"},
    {UCCELLO, CARNIVORO, -1, 0, 1, "Bubo bubo"}, {MAMMIFERO, -1, EUROPA, B(ASIA), 1, "Erinaceus europaeus"}, {MAMMIFERO, -1, -1, 0, 0, "Sciurus vulgaris"},
    {MAMMIFERO, CARNIVORO, -1, 0, 1, "Balaenoptera musculus"}, {PESCI, CARNIVORO, -1, 0, 1, "Carcharodon carcharias"}, {MAMMIFERO, CARNIVORO, -1, 0, 1, "Tursiops truncatus"},
    {MOLLUSCO, CARNIVORO, -1, 0, 0, "Octopus vulgaris"}, {RETTILE, -1, -1, 0, 1, "Caretta caretta"}, {PESCI, ONNIVORO, -1, 0, 2, "Amphiprion ocellaris"},
    {MAMMIFERO, CARNIVORO, ARTIDE, B(NORDAMERICA) | B(ASIA) | B(EUROPA), 0, "Ursus maritimus"}, {MAMMIFERO, CARNIVORO, ARTIDE, B(NORDAMERICA) | B(ASIA) | B(EUROPA), 1, "Odobenus rosmarus"},
    {MAMMIFERO, CARNIVORO, ARTIDE, B(NORDAMERICA) | B(ASIA) | B(EUROPA), 1, "Monodon monoceros"}, {UCCELLO, CARNIVORO, ANTARTIDE, 0, 0, "Aptenodytes forsteri"},
    {MAMMIFERO, CARNIVORO, ANTARTIDE, 0, 1, "Hydrurga leptonyx"}, {MAMMIFERO, CARNIVORO, -1, 0, 1, NULL},
    {MAMMIFERO, CARNIVORO, SUDAMERICA, B(NORDAMERICA), 1, "Panthera onca"}, {UCCELLO, -1, SUDAMERICA, 0, 1, "Ramphastos toco"}, {MAMMIFERO, ERBIVORO, SUDAMERICA, B(NORDAMERICA), 2, "Bradypus variegatus"},
    {RETTILE, CARNIVORO, SUDAMERICA, 0, 2, "Eunectes murinus"}, {MAMMIFERO, INSETTIVORO, SUDAMERICA, B(NORDAMERICA), 1, "Myrmecophaga tridactyla"}, {ANFIBIO, INSETTIVORO, SUDAMERICA, 0, 2, "Dendrobates tinctorius"},
    {RETTILE, ERBIVORO, NORDAMERICA, 0, 1, NULL}, {RETTILE, ERBIVORO, NORDAMERICA, B(EUROPA), 1, NULL}, {RETTILE, CARNIVORO, ASIA, 0, 0, NULL},
    {RETTILE, CARNIVORO, NORDAMERICA, 0, 1, NULL}, {RETTILE, ERBIVORO, NORDAMERICA, 0, 1, NULL}, {RETTILE, CARNIVORO, NORDAMERICA, 0, 2, NULL}};

/* how the foot touches the ground (Impronte, Esperto): track, right answer, and the ones that would be half right (birds also walk on their toes) */
enum { PLANTIGRADO, DIGITIGRADO, UNGULIGRADO, ZIGODATTILO, PALMATO, NFOOT };
static const char *FOOT[NFOOT] = {"Plantigrado: tutta la pianta", "Digitigrado: solo le dita", "Unguligrado: solo gli zoccoli", "Zigodattilo: due dita indietro", "Palmato: dita unite dalla pelle"};
static const char *FOOTWHY[NFOOT] = {"Come te: appoggia tutto il piede, dal tallone alle dita. È molto stabile.", "Cammina sulle dita, con il tallone alzato: i passi sono lunghi e veloci.",
    "Cammina sulla punta delle dita, protetta dallo zoccolo: è fatto per correre.", "Così il gufo afferra bene i rami e le prede.", "La pelle tra le dita spinge l’acqua, come le pinne di un sub."};
static const struct { int track, foot, half; } STEP[] = {{0, DIGITIGRADO, 0}, {2, UNGULIGRADO, B(DIGITIGRADO)}, {3, DIGITIGRADO, 0}, {4, DIGITIGRADO, 0}, {5, UNGULIGRADO, B(DIGITIGRADO)}, {6, PLANTIGRADO, 0},
    {7, ZIGODATTILO, B(DIGITIGRADO)}, {10, PALMATO, B(PLANTIGRADO) | B(DIGITIGRADO)}, {11, DIGITIGRADO, 0}};
enum { NSTEP = (int)(sizeof STEP / sizeof *STEP) };
/* the same tracks in words, in the order of TRACK (Impronte, Difficile) */
static const char *TRACKSAY[NTRACK] = {"Quattro dita, un cuscinetto largo e nessun segno di unghie.", "Un cerchio enorme, quasi liscio.", "Uno zoccolo solo, intero.", "Due dita: una molto grande e una piccola.",
    "Quattro dita, un cuscinetto piccolo e le punte delle unghie.", "Uno zoccolo diviso in due parti uguali.", "Cinque dita, una pianta larga e unghie lunghe.", "Due dita in avanti e due indietro.",
    "Quattro impronte vicine, poi un salto e altre quattro.", "Due file di segni larghi sulla sabbia, fatti con le pinne.", "Tre dita unite da una pelle sottile.", "Un’impronta lunga quasi un metro: tre dita con gli artigli."};

/* ready questions. who: the picture (-1 none). The first answer is the right one */
typedef struct { int who; const char *ask, *a[4], *why; } Ready;
enum { NWHERE = 12, NEAT = 12, NWORD = 10, NBALANCE = 10 };
static const Ready WHERE4[NWHERE] = {               /* Dove vivo?, Esperto */
    {29, "In quale Paese vive la rana freccia blu?", {"Suriname", "Kenya", "Messico", "Indonesia"}, "Vive nel sud del Suriname, in piccole foreste circondate dalla savana."},
    {5, "In quale zona secca vive il suricato?", {"Kalahari", "Sahara", "Gobi", "Atacama"}, "Il Kalahari è nel sud dell’Africa: caldo, secco, con cespugli ed erba."},
    {32, "In quale deserto sono stati trovati i fossili del velociraptor?", {"Gobi", "Sahara", "Kalahari", "Mojave"}, "Il deserto del Gobi è in Asia, tra la Mongolia e la Cina."},
    {31, "In quale periodo viveva lo stegosauro?", {"Giurassico", "Triassico", "Cretaceo", "Quaternario"}, "Viveva alla fine del Giurassico, circa 150 milioni di anni fa."},
    {34, "In quale periodo viveva il triceratopo?", {"Cretaceo", "Triassico", "Giurassico", "Quaternario"}, "Viveva alla fine del Cretaceo, poco prima dell’estinzione dei dinosauri."},
    {24, "Come si chiama la grande zona umida dove vivono tanti giaguari?", {"Pantanal", "Okavango", "Everglades", "Camargue"}, "Il Pantanal, tra Brasile, Bolivia e Paraguay, è la zona umida tropicale più grande del mondo."},
    {18, "Perché per l’orso polare è un guaio se il ghiaccio sul mare si scioglie?", {"Caccia le foche dal ghiaccio", "Non sa nuotare", "Beve solo ghiaccio", "Ha freddo alle zampe"}, "Aspetta le foche dove salgono a respirare. Senza ghiaccio cacciare è molto più difficile."},
    {21, "Quando depone l’uovo il pinguino imperatore?", {"Quando comincia l’inverno antartico", "In piena estate", "In ogni mese dell’anno", "Quando il ghiaccio è tutto sciolto"}, "L’uovo arriva a maggio o giugno. In Antartide in quei mesi comincia l’inverno."},
    {17, "In quali oceani vive il pesce pagliaccio?", {"Indiano e Pacifico", "Atlantico e Artico", "Solo Atlantico", "Solo Artico"}, "Vive nelle acque calde tra l’Oceano Indiano e il Pacifico, vicino alle barriere coralline."},
    {26, "In quale parte della foresta passa la vita il bradipo?", {"In alto, nella volta degli alberi", "Nel sottobosco", "Sul terreno", "Sulle rive dei fiumi"}, "Vive tra le chiome degli alberi e scende a terra molto di rado."},
    {3, "Com’è il clima della savana?", {"Caldo, con stagione secca e delle piogge", "Freddo tutto l’anno", "Piove forte ogni giorno", "Quattro stagioni, con la neve"}, "Quando arriva la stagione secca le zebre e altri erbivori vanno a cercare acqua ed erba."},
    {33, "Quali dinosauri NON ha mai incontrato il tirannosauro?", {"Quelli del Giurassico", "Quelli del Cretaceo", "Quelli del Nord America", "Quelli con le corna"}, "Tra lo stegosauro e il tirannosauro passarono circa 80 milioni di anni."}};
static const Ready EAT3[NEAT] = {                   /* Cosa mangio?, Difficile */
    {12, "Che cosa mangia l’animale più grande del mondo?", {"Krill", "Tonni", "Foche", "Alghe"}, "La balenottera azzurra mangia tonnellate di krill, dei gamberetti minuscoli."},
    {18, "Che cosa caccia soprattutto l’orso polare?", {"Foche", "Pinguini", "Balene", "Salmoni"}, "Caccia le foche. I pinguini no: vivono dall’altra parte del mondo!"},
    {15, "Con che cosa rompe i gusci il polpo?", {"Con un becco duro", "Con i denti", "Con un sasso", "Con le ventose"}, "In mezzo alle braccia ha un becco duro, simile a quello di un pappagallo."},
    {16, "Perché la tartaruga comune ha una bocca così forte?", {"Per rompere i gusci", "Per scavare il nido", "Per spezzare i coralli", "Per tenersi agli scogli"}, "Schiaccia conchiglie e granchi, che trova sul fondo del mare."},
    {19, "Come trova le conchiglie il tricheco, nel buio del fondo?", {"Con i baffi", "Con le zanne", "Con le orecchie", "Con la coda"}, "Ha centinaia di baffi molto sensibili, come tante piccole dita."},
    {22, "Come mangia il krill la foca leopardo?", {"Filtra l’acqua tra i denti", "Lo prende con le pinne", "Lo succhia dal ghiaccio", "Lo raccoglie con la lingua"}, "I suoi denti hanno tante punte: l’acqua esce e il krill resta in bocca."},
    {27, "Come uccide la preda l’anaconda?", {"La stringe con il corpo", "Con il veleno", "Con un colpo di coda", "Con gli artigli"}, "È un serpente costrittore: non ha veleno."},
    {9, "Che cosa sono le borre del gufo?", {"Palline di ossa e peli", "Uova non nate", "Piume cadute", "Pezzi di nido"}, "Il gufo non digerisce ossa e peli: li risputa in palline, che si chiamano borre."},
    {7, "Perché il cervo mastica anche quando non sta mangiando?", {"Rumina: rimastica l’erba", "Si pulisce i denti", "Ha sempre fame", "Chiama gli altri cervi"}, "È un ruminante: l’erba torna in bocca, così la mastica una seconda volta."},
    {29, "Da dove viene il veleno della rana freccia?", {"Dagli insetti che mangia", "Dall’acqua del fiume", "Dai funghi", "Dalla luce del sole"}, "Negli acquari mangia insetti diversi, e non è velenosa."},
    {28, "Perché il formichiere mangia poco da ogni formicaio?", {"Per tornarci un’altra volta", "Perché ha poca fame", "Perché ha paura del buio", "Perché si annoia"}, "Le formiche si difendono, e il formicaio resta vivo: ci sarà cibo anche dopo."},
    {35, "Come sappiamo che cosa mangiava lo pteranodonte?", {"C’erano resti di pesce nei fossili", "Lo raccontano i libri antichi", "Dal colore delle ali", "Dalle sue uova"}, "In alcuni fossili gli scienziati hanno trovato delle ossa di pesce."}};
static const Ready EAT4[NWORD] = {                  /* Cosa mangio?, Esperto */
    {28, "Come si chiama un animale che mangia formiche e termiti?", {"Mirmecofago", "Folivoro", "Piscivoro", "Frugivoro"}, "Il nome scientifico del formichiere gigante comincia proprio così: Myrmecophaga."},
    {26, "Come si chiama un animale che mangia soprattutto foglie?", {"Folivoro", "Granivoro", "Piscivoro", "Frugivoro"}, "Le foglie danno poca energia. Anche per questo il bradipo è così lento."},
    {25, "Come si chiama un animale che mangia soprattutto frutta?", {"Frugivoro", "Folivoro", "Granivoro", "Piscivoro"}, "Il tucano aiuta la foresta: porta lontano i semi dei frutti che mangia."},
    {35, "Come si chiama un animale che mangia soprattutto pesce?", {"Piscivoro", "Folivoro", "Mirmecofago", "Granivoro"}, "Anche il delfino e il pinguino imperatore sono piscivori."},
    {12, "Che cosa sono i fanoni della balenottera?", {"Lamine che filtrano l’acqua", "Denti molto lunghi", "Pinne sul dorso", "Buchi per respirare"}, "Sono di cheratina, come le tue unghie: l’acqua esce e il krill resta dentro."},
    {7, "Quante parti ha lo stomaco di un ruminante come il cervo?", {"Quattro", "Una", "Due", "Otto"}, "Rumine, reticolo, omaso e abomaso. Nel rumine i batteri digeriscono l’erba."},
    {3, "La zebra non rumina. Dove digerisce l’erba con l’aiuto dei batteri?", {"Nell’intestino", "Nella bocca", "Nel fegato", "In uno stomaco con quattro parti"}, "Succede nell’ultima parte dell’intestino, come nel cavallo."},
    {0, "Come si chiamano i denti che nel leone tagliano la carne come forbici?", {"Ferini", "Incisivi", "Denti da latte", "Fanoni"}, "I canini afferrano la preda, i denti ferini tagliano la carne."},
    {23, "Come si chiama un cacciatore che nessun altro animale caccia?", {"Superpredatore", "Decompositore", "Consumatore primario", "Parassita"}, "L’orca non ha predatori naturali: è in cima alla catena alimentare."},
    {11, "Come si chiama un animale che mangia soprattutto semi?", {"Granivoro", "Piscivoro", "Folivoro", "Mirmecofago"}, "Lo scoiattolo nasconde i semi. Quelli dimenticati a volte germogliano."}};
static const Ready BALANCE[NBALANCE] = {            /* Chi mangia chi?, Esperto */
    {0, "Perché una catena alimentare ha quasi sempre pochi anelli?", {"A ogni passaggio si perde energia", "Gli animali sono pochi", "I predatori sono pigri", "Le piante crescono piano"}, "Dopo quattro o cinque anelli resta troppo poca energia."},
    {3, "Quanta energia passa in media da un anello della catena all’altro?", {"Circa il 10 per cento", "Circa il 50 per cento", "Circa il 90 per cento", "Tutta"}, "Il resto serve per vivere e muoversi, o si perde come calore."},
    {7, "Se spariscono i predatori, che cosa succede spesso agli erbivori?", {"Aumentano, e le piante diminuiscono", "Spariscono subito", "Diventano carnivori", "Non cambia niente"}, "Predatori, erbivori e piante si tengono in equilibrio."},
    {-1, "Chi trasforma foglie morte e resti in sostanze utili per le piante?", {"I decompositori", "I produttori", "I superpredatori", "Gli erbivori"}, "Sono soprattutto batteri e funghi. Senza di loro il terreno diventerebbe povero."},
    {12, "Chi sono i produttori più importanti nel mare aperto?", {"Il fitoplancton", "I coralli", "Il krill", "Le conchiglie"}, "Sono alghe e altri esseri minuscoli, che vivono con la luce del Sole."},
    {17, "Il pesce pagliaccio e l’anemone si aiutano a vicenda. Come si chiama?", {"Mutualismo", "Parassitismo", "Predazione", "Migrazione"}, "L’anemone lo protegge, e il pesce lo tiene pulito e lo difende."},
    {-1, "Come si procura l’energia una pianta?", {"Con la luce, cioè la fotosintesi", "Mangiando la terra", "Dalle radici degli alberi vicini", "Con la decomposizione"}, "Con luce, acqua e anidride carbonica fa gli zuccheri. Per questo si chiama produttore."},
    {29, "I colori vivaci della rana freccia sono un avviso. Come si chiama?", {"Aposematismo", "Mimetismo", "Letargo", "Metamorfosi"}, "Chi l’ha assaggiata una volta ricorda quel colore, e la lascia stare."},
    {13, "In mare chi raccoglie nel corpo più mercurio?", {"I predatori in cima alla catena", "Le alghe", "Il krill", "I pesci più piccoli"}, "Il mercurio passa da preda a predatore e si accumula, anello dopo anello."},
    {33, "Perché in un ambiente ci sono molti più erbivori che grandi predatori?", {"C’è più energia vicino alle piante", "I predatori dormono di più", "Gli erbivori sono più furbi", "I predatori vivono solo di notte"}, "Per nutrire pochi predatori servono molte prede, e per loro moltissime piante."}};
