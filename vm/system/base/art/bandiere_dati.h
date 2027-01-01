/* Made by art_bandiere.py: do not edit. Flags: flag-icons, MIT. */
/* for each country of mondo_dati.h: the six flags that look most like its own */
static const unsigned char ALIKE[NC + 1][6] = {{0},
 {119, 42, 109, 143, 93, 146}, /* ALB: KGZ CHE CHN TUR TUN VNM */
 {25, 34, 4, 86, 76, 152}, /* AND: MDA ROU BEL SEN MLI BRB */
 {44, 20, 30, 10, 61, 114}, /* AUT: HUN LVA NLD DNK EGY IRQ */
 {34, 86, 2, 76, 25, 142}, /* BEL: ROU SEN AND MLI MDA TLS */
 {65, 50, 173, 196, 74, 79}, /* BLR: GHA BFA BOL VUT MAR MWI */
 {2, 34, 152, 171, 25, 57}, /* BIH: AND ROU BRB VCT MDA COM */
 {35, 38, 39, 8, 31, 22}, /* BGR: RUS SVK SVN CZE POL LTU */
 {175, 31, 35, 7, 38, 39}, /* CZE: CHL POL RUS BGR SVK SVN */
 {180, 30, 147, 44, 61, 114}, /* HRV: PRY NLD YEM HUN EGY IRQ */
 {20, 3, 74, 143, 146, 109}, /* DNK: LVA AUT MAR TUR VNM CHN */
 {37, 51, 12, 77, 139, 43}, /* EST: SRB BWA FIN MOZ THA UKR */
 {117, 37, 35, 139, 60, 46}, /* FIN: JPN SRB RUS THA DZA CYP */
 {165, 18, 179, 16, 34, 86}, /* FRA: MEX ITA PER IRL ROU SEN */
 {79, 70, 77, 95, 149, 43}, /* DEU: MWI KEN MOZ UGA ATG UKR */
 {166, 168, 160, 172, 186, 19}, /* GRC: NIC SLV HND ARG FSM KOS */
 {18, 165, 13, 82, 86, 179}, /* IRL: ITA MEX FRA NGA SEN PER */
 {41, 19, 160, 188, 168, 189}, /* ISL: SWE KOS HND MHL SLV NRU */
 {165, 13, 16, 82, 86, 179}, /* ITA: MEX FRA IRL NGA SEN PER */
 {188, 193, 17, 151, 189, 58}, /* KOS: MHL SLB ISL BLZ NRU CPV */
 {10, 3, 74, 44, 30, 29}, /* LVA: DNK AUT MAR HUN NLD NOR */
 {161, 197, 74, 132, 144, 149}, /* LIE: HTI WSM MAR PHL TWN ATG */
 {183, 126, 176, 177, 158, 7}, /* LTU: VEN MMR COL ECU GRD BGR */
 {180, 30, 44, 9, 81, 140}, /* LUX: PRY NLD HUN HRV NER TJK */
 {106, 135, 75, 10, 132, 194}, /* MLT: BHR QAT MDG DNK PHL TON */
 {2, 34, 76, 86, 4, 152}, /* MDA: AND ROU MLI SEN BEL BRB */
 {137, 111, 37, 187, 46, 153}, /* MCO: SGP IDN SRB KIR CYP CAN */
 {146, 74, 109, 143, 93, 119}, /* MNE: VNM MAR CHN TUR TUN KGZ */
 {146, 27, 109, 119, 74, 143}, /* MKD: VNM MNE CHN KGZ MAR TUR */
 {74, 20, 67, 148, 3, 197}, /* NOR: MAR LVA GMB MDV AUT WSM */
 {180, 44, 9, 61, 114, 3}, /* NLD: PRY HUN HRV EGY IRQ AUT */
 {175, 8, 38, 35, 7, 39}, /* POL: CHL CZE SVK RUS BGR SVN */
 {142, 119, 86, 49, 144, 76}, /* PRT: TLS KGZ SEN BEN TWN MLI */
 {170, 110, 181, 128, 133, 51}, /* GBR: USA GEO SUR MYS PRK BWA */
 {2, 25, 76, 4, 86, 152}, /* ROU: AND MDA MLI BEL SEN BRB */
 {7, 38, 39, 8, 31, 183}, /* RUS: BGR SVK SVN CZE POL VEN */
 {186, 88, 46, 172, 121, 159}, /* SMR: FSM SOM CYP ARG KOR GTM */
 {137, 111, 187, 139, 12, 103}, /* SRB: SGP IDN KIR THA FIN ARM */
 {35, 7, 39, 31, 8, 175}, /* SVK: RUS BGR SVN POL CZE CHL */
 {35, 38, 7, 8, 31, 183}, /* SVN: RUS SVK BGR CZE POL VEN */
 {146, 74, 27, 28, 20, 109}, /* ESP: VNM MAR MNE MKD LVA CHN */
 {17, 19, 64, 189, 105, 174}, /* SWE: ISL KOS GAB NRU BGD BRA */
 {119, 93, 1, 143, 109, 146}, /* CHE: KGZ TUN ALB TUR CHN VNM */
 {83, 77, 161, 21, 52, 14}, /* UKR: RWA MOZ HTI LIE CAF DEU */
 {30, 180, 140, 3, 61, 81}, /* HUN: NLD PRY TJK AUT EGY NER */
 {129, 46, 108, 60, 117, 121}, /* VAT: NPL CYP BTN DZA JPN KOR */
 {117, 121, 129, 110, 172, 137}, /* CYP: JPN KOR NPL GEO ARG SGP */
 {192, 196, 5, 50, 74, 72}, /* AGO: PNG VUT BLR BFA MAR LBY */
 {78, 126, 123, 170, 139, 71}, /* BDI: MRT MMR LAO USA THA LBR */
 {54, 56, 86, 76, 34, 32}, /* BEN: CMR COG SEN MLI ROU PRT */
 {196, 5, 173, 65, 67, 99}, /* BFA: VUT BLR BOL GHA GMB MUS */
 {186, 185, 172, 191, 88, 159}, /* BWA: FSM FJI ARG PLW SOM GTM */
 {43, 161, 77, 73, 33, 113}, /* CAF: UKR HTI MOZ LSO GBR IRN */
 {82, 179, 66, 159, 153, 178}, /* CIV: NGA PER GIN GTM CAN GUY */
 {49, 56, 32, 197, 125, 40}, /* CMR: BEN COG PRT WSM LKA ESP */
 {118, 19, 80, 88, 186, 188}, /* COD: KAZ KOS NAM SOM FSM MHL */
 {49, 76, 86, 163, 34, 32}, /* COG: BEN MLI SEN KNA ROU PRT */
 {49, 96, 6, 8, 22, 180}, /* COM: BEN ZAF BIH CZE LTU PRY */
 {189, 19, 120, 21, 184, 190}, /* CPV: NRU KOS KHM LIE AUS NZL */
 {145, 172, 186, 75, 164, 51}, /* DJI: UZB ARG FSM MDG LCA BWA */
 {129, 12, 170, 45, 128, 16}, /* DZA: NPL FIN USA VAT MYS IRL */
 {114, 147, 44, 30, 180, 140}, /* EGY: IRQ YEM HUN NLD PRY TJK */
 {178, 89, 181, 74, 133, 90}, /* ERI: GUY STP SUR MAR PRK SWZ */
 {21, 113, 163, 149, 161, 122}, /* ETH: LIE IRN KNA ATG HTI KWT */
 {41, 87, 178, 174, 150, 89}, /* GAB: SWE SLE GUY BRA BHS STP */
 {173, 5, 50, 196, 67, 40}, /* GHA: BOL BLR BFA VUT GMB ESP */
 {68, 178, 158, 171, 152, 53}, /* GIN: GNB GUY GRD VCT BRB CIV */
 {65, 50, 44, 196, 5, 29}, /* GMB: GHA BFA HUN VUT BLR NOR */
 {66, 50, 176, 196, 130, 178}, /* GNB: GIN BFA COL VUT OMN GUY */
 {113, 122, 3, 20, 102, 138}, /* GNQ: IRN KWT AUT LVA ARE SYR */
 {79, 156, 116, 136, 85, 5}, /* KEN: MWI DMA JOR SAU SDS BLR */
 {128, 170, 10, 20, 157, 139}, /* LBR: MYS USA DNK LVA DOM THA */
 {196, 47, 50, 192, 67, 99}, /* LBY: VUT AGO BFA PNG GMB MUS */
 {145, 168, 160, 166, 140, 44}, /* LSO: UZB SLV HND NIC TJK HUN */
 {146, 27, 109, 143, 197, 148}, /* MAR: VNM MNE CHN TUR WSM MDV */
 {135, 106, 50, 24, 5, 59}, /* MDG: QAT BHR BFA MLT BLR DJI */
 {86, 34, 25, 4, 2, 56}, /* MLI: SEN ROU MDA BEL AND COG */
 {43, 14, 21, 178, 95, 66}, /* MOZ: UKR DEU LIE GUY UGA GIN */
 {123, 148, 158, 22, 141, 74}, /* MRT: LAO MDV GRD LTU TKM MAR */
 {70, 5, 116, 14, 156, 105}, /* MWI: KEN BLR JOR DEU DMA BGD */
 {105, 141, 196, 136, 193, 100}, /* NAM: BGD TKM VUT SAU SLB SYC */
 {112, 44, 140, 180, 30, 61}, /* NER: IND HUN TJK PRY NLD EGY */
 {18, 16, 53, 165, 159, 13}, /* NGA: ITA IRL CIV MEX GTM FRA */
 {43, 104, 193, 118, 145, 19}, /* RWA: UKR AZE SLB KAZ UZB KOS */
 {114, 61, 147, 192, 44, 47}, /* SDN: IRQ EGY YEM PNG HUN AGO */
 {70, 136, 79, 174, 193, 156}, /* SDS: KEN SAU MWI BRA SLB DMA */
 {76, 34, 165, 4, 25, 2}, /* SEN: MLI ROU MEX BEL MDA AND */
 {166, 168, 160, 30, 145, 180}, /* SLE: NIC SLV HND NLD UZB PRY */
 {186, 159, 164, 191, 118, 51}, /* SOM: FSM GTM LCA PLW KAZ BWA */
 {178, 92, 174, 181, 70, 64}, /* STP: GUY TGO BRA SUR KEN GAB */
 {133, 120, 74, 178, 181, 27}, /* SWZ: PRK KHM MAR GUY SUR MNE */
 {34, 25, 2, 4, 76, 86}, /* TCD: ROU MDA AND BEL MLI SEN */
 {89, 181, 178, 99, 105, 40}, /* TGO: STP SUR GUY MUS BGD ESP */
 {143, 42, 119, 109, 146, 1}, /* TUN: TUR CHE KGZ CHN VNM ALB */
 {163, 136, 174, 141, 156, 118}, /* TZA: KNA SAU BRA TKM DMA KAZ */
 {158, 14, 40, 146, 74, 149}, /* UGA: GRD DEU ESP VNM MAR ATG */
 {196, 67, 136, 50, 141, 84}, /* ZAF: VUT GMB SAU BFA TKM SDN */
 {136, 163, 141, 156, 174, 70}, /* ZMB: SAU KNA TKM DMA BRA KEN */
 {181, 135, 92, 106, 5, 95}, /* ZWE: SUR QAT TGO BHR BLR UGA */
 {50, 196, 173, 65, 5, 72}, /* MUS: BFA VUT BOL GHA BLR LBY */
 {80, 5, 187, 157, 196, 71}, /* SYC: NAM BLR KIR DOM VUT LBR */
 {105, 156, 136, 192, 47, 70}, /* AFG: BGD DMA SAU PNG AGO KEN */
 {138, 61, 134, 114, 147, 122}, /* ARE: SYR EGY PSX IRQ YEM KWT */
 {67, 123, 158, 183, 74, 148}, /* ARM: GMB LAO GRD VEN MAR MDV */
 {83, 145, 181, 178, 89, 79}, /* AZE: RWA UZB SUR GUY STP MWI */
 {156, 136, 141, 174, 80, 19}, /* BGD: DMA SAU TKM BRA NAM KOS */
 {135, 24, 75, 194, 143, 74}, /* BHR: QAT MLT MDG TON TUR MAR */
 {108, 125, 177, 126, 22, 176}, /* BRN: BTN LKA ECU MMR LTU COL */
 {126, 40, 177, 125, 176, 28}, /* BTN: MMR ESP ECU LKA COL MKD */
 {146, 143, 74, 93, 119, 27}, /* CHN: VNM TUR MAR TUN KGZ MNE */
 {117, 46, 121, 33, 137, 153}, /* GEO: JPN CYP KOR GBR SGP CAN */
 {137, 37, 187, 46, 153, 170}, /* IDN: SGP SRB KIR CYP CAN USA */
 {81, 140, 44, 61, 114, 180}, /* IND: NER TJK HUN EGY IRQ PRY */
 {69, 3, 138, 122, 87, 63}, /* IRN: GNQ AUT SYR KWT SLE ETH */
 {61, 147, 44, 30, 84, 180}, /* IRQ: EGY YEM HUN NLD SDN PRY */
 {172, 182, 168, 121, 166, 186}, /* ISR: ARG URY SLV KOR NIC FSM */
 {134, 79, 70, 102, 178, 5}, /* JOR: PSX MWI KEN ARE GUY BLR */
 {46, 121, 110, 12, 36, 129}, /* JPN: CYP KOR GEO FIN SMR NPL */
 {195, 88, 191, 186, 19, 51}, /* KAZ: TUV SOM PLW FSM KOS BWA */
 {1, 42, 93, 146, 109, 143}, /* KGZ: ALB CHE TUN VNM CHN TUR */
 {133, 90, 58, 17, 19, 155}, /* KHM: PRK SWZ CPV ISL KOS CUB */
 {46, 117, 115, 110, 172, 36}, /* KOR: CYP JPN ISR GEO ARG SMR */
 {69, 113, 102, 138, 63, 21}, /* KWT: GNQ IRN ARE SYR ETH LIE */
 {148, 151, 78, 74, 67, 20}, /* LAO: MDV BLZ MRT MAR GMB LVA */
 {3, 140, 44, 113, 20, 10}, /* LBN: AUT TJK HUN IRN LVA DNK */
 {27, 74, 146, 28, 40, 109}, /* LKA: MNE MAR VNM MKD ESP CHN */
 {22, 183, 176, 177, 108, 158}, /* MMR: LTU VEN COL ECU BTN GRD */
 {74, 148, 146, 109, 169, 27}, /* MNG: MAR MDV VNM CHN TTO MNE */
 {170, 71, 197, 90, 74, 33}, /* MYS: USA LBR WSM SWZ MAR GBR */
 {46, 60, 45, 117, 121, 31}, /* NPL: CYP DZA VAT JPN KOR POL */
 {5, 68, 175, 109, 31, 104}, /* OMN: BLR GNB CHL CHN POL AZE */
 {135, 136, 75, 141, 193, 190}, /* PAK: QAT SAU MDG TKM SLB NZL */
 {21, 161, 135, 106, 24, 59}, /* PHL: LIE HTI QAT BHR MLT DJI */
 {120, 90, 154, 181, 62, 109}, /* PRK: KHM SWZ CRI SUR ERI CHN */
 {116, 102, 79, 70, 44, 73}, /* PSX: JOR ARE MWI KEN HUN LSO */
 {106, 24, 75, 132, 131, 20}, /* QAT: BHR MLT MDG PHL PAK LVA */
 {141, 105, 156, 174, 193, 97}, /* SAU: TKM BGD DMA BRA SLB ZMB */
 {111, 37, 187, 46, 117, 121}, /* SGP: IDN SRB KIR CYP JPN KOR */
 {102, 61, 114, 147, 160, 113}, /* SYR: ARE EGY IRQ YEM HND IRN */
 {154, 170, 181, 71, 22, 37}, /* THA: CRI USA SUR LBR LTU SRB */
 {44, 81, 61, 30, 147, 112}, /* TJK: HUN NER EGY NLD YEM IND */
 {136, 105, 174, 156, 80, 193}, /* TKM: SAU BGD BRA DMA NAM SLB */
 {146, 74, 143, 27, 192, 197}, /* TLS: VNM MAR TUR MNE PNG WSM */
 {109, 93, 146, 119, 74, 1}, /* TUR: CHN TUN VNM KGZ MAR ALB */
 {197, 1, 119, 143, 109, 21}, /* TWN: WSM ALB KGZ TUR CHN LIE */
 {73, 166, 168, 160, 87, 172}, /* UZB: LSO NIC SLV HND SLE ARG */
 {109, 74, 27, 143, 119, 93}, /* VNM: CHN MAR MNE TUR KGZ TUN */
 {61, 114, 44, 140, 30, 180}, /* YEM: EGY IRQ HUN TJK NLD PRY */
 {74, 123, 146, 158, 169, 27}, /* MDV: MAR LAO VNM GRD TTO MNE */
 {74, 148, 21, 197, 146, 27}, /* ATG: MAR MDV LIE WSM VNM MNE */
 {136, 64, 178, 41, 156, 19}, /* BHS: SAU GAB GUY SWE DMA KOS */
 {123, 19, 161, 152, 58, 190}, /* BLZ: LAO KOS HTI BRB CPV NZL */
 {34, 171, 2, 25, 19, 151}, /* BRB: ROU VCT AND MDA KOS BLZ */
 {179, 165, 10, 74, 146, 18}, /* CAN: PER MEX DNK MAR VNM ITA */
 {181, 133, 155, 139, 120, 33}, /* CRI: SUR PRK CUB THA KHM GBR */
 {154, 120, 178, 181, 19, 58}, /* CUB: CRI KHM GUY SUR KOS CPV */
 {105, 136, 174, 70, 141, 79}, /* DMA: BGD SAU BRA KEN TKM MWI */
 {20, 71, 3, 10, 197, 100}, /* DOM: LVA LBR AUT DNK WSM SYC */
 {148, 74, 22, 78, 146, 123}, /* GRD: MDV MAR LTU MRT VNM LAO */
 {186, 88, 191, 82, 51, 172}, /* GTM: FSM SOM PLW NGA BWA ARG */
 {168, 166, 73, 30, 87, 145}, /* HND: SLV NIC LSO NLD SLE UZB */
 {21, 197, 132, 151, 149, 175}, /* HTI: LIE WSM PHL BLZ ATG CHL */
 {136, 193, 141, 105, 89, 72}, /* JAM: SAU SLB TKM BGD STP LBY */
 {56, 97, 94, 21, 197, 49}, /* KNA: COG ZMB TZA LIE WSM BEN */
 {186, 88, 191, 172, 51, 159}, /* LCA: FSM SOM PLW ARG BWA GTM */
 {13, 18, 16, 86, 179, 82}, /* MEX: FRA ITA IRL SEN PER NGA */
 {168, 160, 87, 145, 73, 172}, /* NIC: SLV HND SLE UZB LSO ARG */
 {137, 187, 13, 165, 16, 121}, /* PAN: SGP KIR FRA MEX IRL KOR */
 {160, 166, 73, 87, 145, 30}, /* SLV: HND NIC LSO SLE UZB NLD */
 {74, 109, 146, 197, 27, 148}, /* TTO: MAR CHN VNM WSM MNE MDV */
 {128, 71, 33, 139, 181, 185}, /* USA: MYS LBR GBR THA SUR FJI */
 {152, 34, 66, 2, 136, 174}, /* VCT: BRB ROU GIN AND SAU BRA */
 {186, 115, 51, 166, 185, 88}, /* ARG: FSM ISR BWA NIC FJI SOM */
 {65, 5, 50, 196, 81, 40}, /* BOL: GHA BLR BFA VUT NER ESP */
 {136, 141, 156, 105, 89, 178}, /* BRA: SAU TKM DMA BGD STP GUY */
 {8, 31, 35, 7, 38, 197}, /* CHL: CZE POL RUS BGR SVK WSM */
 {177, 183, 22, 126, 68, 49}, /* COL: ECU VEN LTU MMR GNB BEN */
 {176, 183, 126, 22, 108, 68}, /* ECU: COL VEN MMR LTU BTN GNB */
 {89, 66, 62, 181, 174, 90}, /* GUY: STP GIN ERI SUR BRA SWZ */
 {13, 165, 18, 93, 153, 10}, /* PER: FRA MEX ITA TUN CAN DNK */
 {30, 44, 9, 61, 114, 147}, /* PRY: NLD HUN HRV EGY IRQ YEM */
 {154, 178, 90, 92, 70, 89}, /* SUR: CRI GUY SWZ TGO KEN STP */
 {115, 121, 46, 12, 36, 159}, /* URY: ISR KOR CYP FIN SMR GTM */
 {22, 176, 126, 177, 35, 123}, /* VEN: LTU COL MMR ECU RUS LAO */
 {190, 189, 19, 136, 195, 141}, /* AUS: NZL NRU KOS SAU TUV TKM */
 {186, 51, 195, 172, 88, 191}, /* FJI: FSM BWA TUV ARG SOM PLW */
 {51, 88, 172, 185, 159, 191}, /* FSM: BWA SOM ARG FJI GTM PLW */
 {137, 50, 185, 111, 37, 44}, /* KIR: SGP BFA FJI IDN SRB HUN */
 {19, 17, 193, 189, 160, 168}, /* MHL: KOS ISL SLB NRU HND SLV */
 {58, 184, 190, 19, 41, 17}, /* NRU: CPV AUS NZL KOS SWE ISL */
 {184, 189, 19, 136, 195, 105}, /* NZL: AUS NRU KOS SAU TUV BGD */
 {186, 159, 88, 51, 118, 164}, /* PLW: FSM GTM SOM BWA KAZ LCA */
 {47, 142, 196, 84, 74, 72}, /* PNG: AGO TLS VUT SDN MAR LBY */
 {136, 19, 188, 141, 105, 80}, /* SLB: SAU KOS MHL TKM BGD NAM */
 {27, 143, 74, 109, 146, 197}, /* TON: MNE TUR MAR CHN VNM WSM */
 {118, 185, 186, 88, 190, 184}, /* TUV: KAZ FJI FSM SOM NZL AUS */
 {50, 72, 5, 47, 65, 67}, /* VUT: BFA LBY BLR AGO GHA GMB */
 {21, 144, 74, 109, 143, 146}, /* WSM: LIE TWN MAR CHN TUR VNM */
};
/* the flags that can be coloured, from the simplest; colours: 0 rosso, 1 arancio, 2 giallo, 3 verde, 4 azzurro, 5 blu, 6 bianco, 7 nero */
static const struct { unsigned char who, n; signed char col[12]; } PAINT[] = {
 {31, 2, {0, 6}}, /* POL */
 {42, 2, {0, 6}}, /* CHE */
 {43, 2, {5, 2}}, /* UKR */
 {88, 2, {4, 6}}, /* SOM */
 {105, 2, {3, 0}}, /* BGD */
 {106, 2, {0, 6}}, /* BHR */
 {111, 2, {0, 6}}, /* IDN */
 {117, 2, {0, 6}}, /* JPN */
 {135, 2, {0, 6}}, /* QAT */
 {146, 2, {0, 2}}, /* VNM */
 {191, 2, {4, 2}}, /* PLW */
 {3, 3, {0, 0, 6}}, /* AUT */
 {4, 3, {7, 0, 2}}, /* BEL */
 {7, 3, {3, 0, 6}}, /* BGR */
 {8, 3, {5, 0, 6}}, /* CZE */
 {11, 3, {7, 5, 6}}, /* EST */
 {13, 3, {5, 0, 6}}, /* FRA */
 {14, 3, {7, 0, 2}}, /* DEU */
 {16, 3, {3, 1, 6}}, /* IRL */
 {18, 3, {3, 0, 6}}, /* ITA */
 {20, 3, {0, 0, 6}}, /* LVA */
 {22, 3, {3, 0, 2}}, /* LTU */
 {30, 3, {5, 0, 6}}, /* NLD */
 {34, 3, {5, 0, 2}}, /* ROU */
 {35, 3, {5, 0, 6}}, /* RUS */
 {44, 3, {3, 0, 6}}, /* HUN */
 {49, 3, {3, 0, 2}}, /* BEN */
 {50, 3, {3, 0, 2}}, /* BFA */
 {53, 3, {3, 1, 6}}, /* CIV */
 {56, 3, {3, 0, 2}}, /* COG */
 {64, 3, {3, 5, 2}}, /* GAB */
 {66, 3, {3, 0, 2}}, /* GIN */
 {75, 3, {3, 0, 6}}, /* MDG */
 {76, 3, {3, 0, 2}}, /* MLI */
 {82, 3, {3, 3, 6}}, /* NGA */
 {87, 3, {5, 3, 6}}, /* SLE */
 {103, 3, {5, 0, 2}}, /* ARM */
 {143, 3, {0, 6, 6}}, /* TUR */
 {147, 3, {7, 0, 6}}, /* YEM */
 {148, 3, {3, 0, 6}}, /* MDV */
 {176, 3, {5, 0, 2}}, /* COL */
 {179, 3, {0, 0, 6}}, /* PER */
 {194, 3, {0, 0, 6}}, /* TON */
 {54, 4, {3, 0, 2, 2}}, /* CMR */
 {59, 4, {3, 4, 0, 6}}, /* DJI */
 {68, 4, {7, 3, 0, 2}}, /* GNB */
 {81, 4, {3, 1, 1, 6}}, /* NER */
 {84, 4, {7, 3, 0, 6}}, /* SDN */
 {86, 4, {3, 3, 0, 2}}, /* SEN */
 {93, 4, {0, 0, 0, 6}}, /* TUN */
 {99, 4, {3, 5, 0, 2}}, /* MUS */
 {102, 4, {7, 3, 0, 6}}, /* ARE */
 {122, 4, {7, 3, 0, 6}}, /* KWT */
 {123, 4, {5, 0, 0, 6}}, /* LAO */
 {131, 4, {3, 6, 6, 6}}, /* PAK */
 {134, 4, {7, 3, 0, 6}}, /* PSX */
 {142, 4, {7, 0, 2, 6}}, /* TLS */
 {150, 4, {7, 5, 5, 2}}, /* BHS */
 {152, 4, {7, 5, 5, 2}}, /* BRB */
 {153, 4, {0, 0, 0, 6}}, /* CAN */
 {164, 4, {7, 4, 2, 6}}, /* LCA */
 {175, 4, {5, 0, 6, 6}}, /* CHL */
 {189, 4, {5, 5, 1, 6}}, /* NRU */
 {10, 5, {0, 0, 0, 0, 6}}, /* DNK */
 {12, 5, {5, 6, 6, 6, 6}}, /* FIN */
 {41, 5, {5, 5, 5, 5, 2}}, /* SWE */
 {51, 5, {7, 4, 4, 6, 6}}, /* BWA */
 {60, 5, {3, 3, 0, 0, 6}}, /* DZA */
 {65, 5, {7, 3, 0, 2, 2}}, /* GHA */
 {67, 5, {5, 3, 0, 6, 6}}, /* GMB */
 {72, 5, {7, 3, 0, 6, 6}}, /* LBY */
 {78, 5, {3, 0, 0, 2, 2}}, /* MRT */
 {94, 5, {7, 4, 3, 2, 2}}, /* TZA */
 {100, 5, {5, 3, 0, 2, 6}}, /* SYC */
 {104, 5, {4, 3, 0, 6, 6}}, /* AZE */
 {116, 5, {7, 3, 0, 6, 6}}, /* JOR */
 {126, 5, {3, 3, 0, 2, 6}}, /* MMR */
 {139, 5, {5, 0, 0, 6, 6}}, /* THA */
 {149, 5, {7, 5, 0, 2, 6}}, /* ATG */
 {154, 5, {5, 5, 0, 6, 6}}, /* CRI */
 {162, 5, {7, 7, 3, 3, 2}}, /* JAM */
 {169, 5, {7, 0, 0, 6, 6}}, /* TTO */
 {178, 5, {7, 3, 0, 2, 6}}, /* GUY */
 {186, 5, {5, 6, 6, 6, 6}}, /* FSM */
 {188, 5, {5, 5, 1, 6, 6}}, /* MHL */
 {47, 6, {7, 0, 2, 2, 2, 2}}, /* AGO */
 {55, 6, {5, 5, 0, 2, 2, 2}}, /* COD */
 {89, 6, {7, 7, 3, 3, 0, 2}}, /* STP */
 {138, 6, {7, 3, 0, 0, 0, 6}}, /* SYR */
 {167, 6, {5, 5, 0, 0, 6, 6}}, /* PAN */
 {171, 6, {5, 3, 3, 3, 3, 2}}, /* VCT */
 {181, 6, {3, 3, 0, 2, 6, 6}}, /* SUR */
 {38, 7, {5, 5, 5, 0, 0, 6, 6}}, /* SVK */
 {85, 7, {7, 4, 3, 0, 2, 6, 6}}, /* SDS */
 {92, 7, {3, 3, 3, 0, 2, 2, 6}}, /* TGO */
 {96, 7, {7, 5, 3, 0, 2, 6, 6}}, /* ZAF */
 {132, 7, {5, 0, 2, 2, 2, 2, 6}}, /* PHL */
 {133, 7, {5, 5, 0, 0, 6, 6, 6}}, /* PRK */
 {155, 7, {5, 5, 5, 0, 6, 6, 6}}, /* CUB */
 {163, 7, {7, 3, 0, 2, 2, 6, 6}}, /* KNA */
 {19, 8, {5, 1, 6, 6, 6, 6, 6, 6}}, /* KOS */
 {193, 8, {5, 3, 2, 6, 6, 6, 6, 6}}, /* SLB */
 {196, 8, {7, 7, 7, 3, 0, 2, 2, 2}}, /* VUT */
 {17, 9, {5, 5, 5, 5, 0, 6, 6, 6, 6}}, /* ISL */
 {29, 9, {5, 0, 0, 0, 0, 6, 6, 6, 6}}, /* NOR */
 {110, 9, {0, 0, 0, 0, 0, 6, 6, 6, 6}}, /* GEO */
 {28, 10, {0, 2, 2, 2, 2, 2, 2, 2, 2, 2}}, /* MKD */
 {52, 10, {5, 5, 3, 3, 0, 2, 2, 2, 6, 6}}, /* CAF */
 {15, 11, {4, 4, 4, 4, 4, 4, 4, 6, 6, 6, 6}}, /* GRC */
};
#define NPAINT ((int)SDL_arraysize(PAINT))
