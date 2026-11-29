#ifndef NAMEDAYS_EN_H
#define NAMEDAYS_EN_H
// clang-format off

/*-- Name day table -- Names for each day of the year (leap year, 366 days).
If there are several names on a given day, they are separated by commas and the program
will rotate them every 4 seconds.
Based on the traditional Western (Catholic / Anglican) calendar of saints and common public holidays.
Keep every day's string under 79 bytes and every single name under 31 bytes.
*/

const char* nameday_label = "Name day:";

const char* const namedays[] = {
  // January
  "New Year's Day",          // 1
  "Basil,Gregory",           // 2
  "Genevieve",               // 3
  "Angela,Elizabeth",        // 4
  "Edward,Simeon",           // 5
  "Epiphany",                // 6
  "Raymond,Lucian",          // 7
  "Severinus,Gudula",        // 8
  "Julian,Adrian",           // 9
  "Paul,William",            // 10
  "Theodosius,Hyginus",      // 11
  "Tatiana,Ernest",          // 12
  "Hilary,Veronica",         // 13
  "Felix,Malachi",           // 14
  "Maurus,Ita",              // 15
  "Marcellus,Berard",        // 16
  "Anthony,Roseline",        // 17
  "Prisca,Margaret",         // 18
  "Marius,Wulfstan",         // 19
  "Fabian,Sebastian",        // 20
  "Agnes",                   // 21
  "Vincent,Anastasius",      // 22
  "Emerentiana,Ildefonsus",  // 23
  "Francis,Timothy",         // 24
  "Paul,Ananias",            // 25
  "Timothy,Titus",           // 26
  "Angela,Julian",           // 27
  "Thomas,Charlemagne",      // 28
  "Gildas,Valerius",         // 29
  "Martina,Hyacintha",       // 30
  "John,Marcella",           // 31

  // February
  "Brigid,Ignatius",         // 1
  "Candlemas",               // 2
  "Blaise,Anskar",           // 3
  "Andrew,Joan",             // 4
  "Agatha",                  // 5
  "Dorothy,Titus",           // 6
  "Richard,Romuald",         // 7
  "Jerome,Josephine",        // 8
  "Apollonia,Teilo",         // 9
  "Scholastica",             // 10
  "Lazarus,Benedict",        // 11
  "Julian,Eulalia",          // 12
  "Catherine,Fabiola",       // 13
  "Valentine's Day",         // 14
  "Claude,Jordan",           // 15
  "Juliana,Daniel",          // 16
  "Alexis,Fintan",           // 17
  "Simeon,Flavian",          // 18
  "Conrad,Boniface",         // 19
  "Leo,Eucherius",           // 20
  "Peter,Eleanor",           // 21
  "Margaret,Isabel",         // 22
  "Polycarp,Romana",         // 23
  "Matthias,Montanus",       // 24
  "Walburga,Victorinus",     // 25
  "Alexander,Porphyry",      // 26
  "Gabriel,Leander",         // 27
  "Oswald,Hilary",           // 28
  "Cassian,Leap Day",        // 29

  // March
  "David,Albinus",           // 1
  "Chad,Agnes",              // 2
  "Cunegund,Marinus",        // 3
  "Casimir,Adrian",          // 4
  "Piran,Kieran",            // 5
  "Colette,Fridolin",        // 6
  "Perpetua,Felicity",       // 7
  "John,Felix",              // 8
  "Frances,Dominic",         // 9
  "John,Simplicius",         // 10
  "Constantine,Aengus",      // 11
  "Gregory,Maximilian",      // 12
  "Roderic,Euphrasia",       // 13
  "Matilda,Leobinus",        // 14
  "Louise,Clement",          // 15
  "Abraham,Julian",          // 16
  "Patrick",                 // 17
  "Cyril,Edward",            // 18
  "Joseph",                  // 19
  "Cuthbert,Martin",         // 20
  "Benedict,Serapion",       // 21
  "Basil,Lea",               // 22
  "Turibius,Victorian",      // 23
  "Gabriel,Catherine",       // 24
  "Annunciation,Dismas",     // 25
  "Ludger,Emmanuel",         // 26
  "Rupert,Lydia",            // 27
  "Gontran,Tutilo",          // 28
  "Eustace,Ludolf",          // 29
  "John,Regulus",            // 30
  "Benjamin,Balbina",        // 31

  // April
  "Hugh,Valery",             // 1
  "Francis,Mary",            // 2
  "Richard,Sixtus",          // 3
  "Isidore,Ambrose",         // 4
  "Vincent,Juliana",         // 5
  "Celestine,Sixtus",        // 6
  "John,Herman",             // 7
  "Julia,Dionysius",         // 8
  "Mary,Hugh",               // 9
  "Fulbert,Magdalene",       // 10
  "Stanislaus,Gemma",        // 11
  "Zeno,Julius",             // 12
  "Martin,Hermenegild",      // 13
  "Lydwina,Justin",          // 14
  "Anastasia,Padarn",        // 15
  "Bernadette,Drogo",        // 16
  "Anicetus,Robert",         // 17
  "Apollonius,Galdinus",     // 18
  "Leo,Ursmar",              // 19
  "Agnes,Marcian",           // 20
  "Anselm,Conrad",           // 21
  "Leonides,Opportuna",      // 22
  "St George's Day",         // 23
  "Fidelis,Mellitus",        // 24
  "Mark",                    // 25
  "Cletus,Marcellinus",      // 26
  "Zita,Peter",              // 27
  "Peter,Paul",              // 28
  "Catherine,Hugh",          // 29
  "Pius,Catherine",          // 30

  // May
  "Labour Day,Joseph",       // 1
  "Athanasius,Boris",        // 2
  "Philip,James",            // 3
  "Florian,Monica",          // 4
  "Hilary,Angelo",           // 5
  "Evodius,Petronax",        // 6
  "Stanislaus,Domitilla",    // 7
  "Victor,Desiderius",       // 8
  "Pachomius,Hermas",        // 9
  "Antoninus,Job",           // 10
  "Mamertus,Francis",        // 11
  "Pancras,Nereus",          // 12
  "Servatius,Glycerius",     // 13
  "Matthias,Boniface",       // 14
  "Isidore,Dymphna",         // 15
  "Brendan,Peregrine",       // 16
  "Paschal,Madeleine",       // 17
  "John,Eric",               // 18
  "Dunstan,Celestine",       // 19
  "Bernardine,Ethelbert",    // 20
  "Constantine,Helena",      // 21
  "Rita,Julia",              // 22
  "Desiderius,Ivo",          // 23
  "Vincent,Joanna",          // 24
  "Bede,Urban",              // 25
  "Philip,Augustine",        // 26
  "Augustine,Bruno",         // 27
  "Germanus,Bernard",        // 28
  "Maximinus,Bona",          // 29
  "Joan,Ferdinand",          // 30
  "Petronilla,Angela",       // 31

  // June
  "Justin,Ronan",            // 1
  "Erasmus,Marcellinus",     // 2
  "Charles,Kevin",           // 3
  "Quirinus,Francis",        // 4
  "Boniface,Dorotheus",      // 5
  "Norbert,Claude",          // 6
  "Robert,Willibald",        // 7
  "Medard,William",          // 8
  "Columba,Ephrem",          // 9
  "Margaret,Getulius",       // 10
  "Barnabas",                // 11
  "Leo,Onuphrius",           // 12
  "Anthony,Aquilina",        // 13
  "Basil,Methodius",         // 14
  "Vitus,Germaine",          // 15
  "Lutgardis,Aurelian",      // 16
  "Adolf,Alban",             // 17
  "Marina,Elizabeth",        // 18
  "Juliana,Romuald",         // 19
  "Silverius,Florentina",    // 20
  "Aloysius,Engelbert",      // 21
  "Alban,Paulinus",          // 22
  "Etheldreda,Joseph",       // 23
  "John the Baptist",        // 24
  "William,Prosper",         // 25
  "Anthelm,Pelagius",        // 26
  "Cyril,Ladislaus",         // 27
  "Irenaeus,Paul",           // 28
  "Peter,Paul",              // 29
  "Emily,Theobald",          // 30

  // July
  "Aaron,Junipero",          // 1
  "Oliver,Otto",             // 2
  "Thomas,Leo",              // 3
  "Independence Day,Elizabeth", // 4
  "Anthony,Zoe",             // 5
  "Maria,Goretti",           // 6
  "Willibald,Pantaenus",     // 7
  "Elizabeth,Adrian",        // 8
  "Veronica,Everild",        // 9
  "Amalia,Rufina",           // 10
  "Benedict,Olga",           // 11
  "John,Veronica",           // 12
  "Henry,Joel",              // 13
  "Camillus,Bonaventure",    // 14
  "Swithin,Donald",          // 15
  "Carmel,Eustace",          // 16
  "Alexis,Leo",              // 17
  "Frederick,Camillus",      // 18
  "Vincent,Macrina",         // 19
  "Margaret,Elijah",         // 20
  "Daniel,Lawrence",         // 21
  "Mary Magdalene",          // 22
  "Bridget,Apollinaris",     // 23
  "Christina,Declan",        // 24
  "James,Christopher",       // 25
  "Anne,Joachim",            // 26
  "Pantaleon,Natalia",       // 27
  "Samson,Victor",           // 28
  "Martha,Olaf",             // 29
  "Peter,Julitta",           // 30
  "Ignatius,Joseph",         // 31

  // August
  "Alphonsus,Peter",         // 1
  "Eusebius,Stephen",        // 2
  "Lydia,Nicodemus",         // 3
  "Dominic,John",            // 4
  "Oswald,Nonna",            // 5
  "Justus,Hormisdas",        // 6
  "Cajetan,Donatus",         // 7
  "Dominic,Cyriacus",        // 8
  "Romanus,Edith",           // 9
  "Lawrence,Philomena",      // 10
  "Clare,Tiburtius",         // 11
  "Clare,Hilaria",           // 12
  "Hippolytus,Cassian",      // 13
  "Maximilian,Eusebius",     // 14
  "Mary,Tarsicius",          // 15
  "Stephen,Roch",            // 16
  "Hyacinth,Clare",          // 17
  "Helena,Agapitus",         // 18
  "John,Louis",              // 19
  "Bernard,Samuel",          // 20
  "Pius,Jane",               // 21
  "Timothy,Symphorian",      // 22
  "Rose,Philip",             // 23
  "Bartholomew",             // 24
  "Louis,Joseph",            // 25
  "Zephyrinus,Elizabeth",    // 26
  "Monica,Caesarius",        // 27
  "Augustine,Hermes",        // 28
  "Sabina,John",             // 29
  "Rose,Felix",              // 30
  "Aidan,Raymond",           // 31

  // September
  "Giles,Verena",            // 1
  "Ingrid,Stephen",          // 2
  "Gregory,Phoebe",          // 3
  "Rosalia,Moses",           // 4
  "Teresa,Laurence",         // 5
  "Eleutherius,Zacharias",   // 6
  "Regina,Cloud",            // 7
  "Adrian,Natalie",          // 8
  "Peter,Gorgonius",         // 9
  "Nicholas,Pulcheria",      // 10
  "Protus,Hyacinth",         // 11
  "Guy,Eanswythe",           // 12
  "John,Amatus",             // 13
  "Cyprian,Notburga",        // 14
  "Dolores,Nicomedes",       // 15
  "Cornelius,Ninian",        // 16
  "Hildegard,Robert",        // 17
  "Joseph,Sophia",           // 18
  "Januarius,Theodore",      // 19
  "Eustace,Candida",         // 20
  "Matthew",                 // 21
  "Maurice,Thomas",          // 22
  "Linus,Thecla",            // 23
  "Gerard,Pacific",          // 24
  "Cleopas,Finbar",          // 25
  "Cosmas,Damian",           // 26
  "Vincent,Elzear",          // 27
  "Wenceslaus,Lioba",        // 28
  "Michael,Gabriel",         // 29
  "Jerome,Gregory",          // 30

  // October
  "Remigius,Teresa",         // 1
  "Guardian Angels",         // 2
  "Gerard,Therese",          // 3
  "Francis,Aurea",           // 4
  "Placid,Flavia",           // 5
  "Bruno,Faith",             // 6
  "Justina,Mark",            // 7
  "Pelagia,Brigid",          // 8
  "Denis,Louis",             // 9
  "Francis,Daniel",          // 10
  "Alexander,Soledad",       // 11
  "Wilfrid,Edwin",           // 12
  "Edward,Gerald",           // 13
  "Callistus,Justus",        // 14
  "Teresa,Hedwig",           // 15
  "Margaret,Gall",           // 16
  "Ignatius,Margaret",       // 17
  "Luke",                    // 18
  "Isaac,Paul",              // 19
  "Irene,Artemius",          // 20
  "Ursula,Hilarion",         // 21
  "Cordula,Philip",          // 22
  "John,Severin",            // 23
  "Raphael,Martin",          // 24
  "Crispin,Crispinian",      // 25
  "Evaristus,Lucian",        // 26
  "Frumentius,Sabina",       // 27
  "Simon,Jude",              // 28
  "Narcissus,Theuderius",    // 29
  "Marcellus,Serapion",      // 30
  "Quentin,Wolfgang",        // 31

  // November
  "All Saints",              // 1
  "Victorinus,Marcian",      // 2
  "Martin,Hubert",           // 3
  "Charles,Vitalis",         // 4
  "Elizabeth,Zachary",       // 5
  "Leonard,Melaine",         // 6
  "Willibrord,Engelbert",    // 7
  "Godfrey,Willehad",        // 8
  "Theodore,Benignus",       // 9
  "Leo,Andrew",              // 10
  "Martin,Menas",            // 11
  "Josaphat,Cunibert",       // 12
  "Frances,Brice",           // 13
  "Lawrence,Dyfrig",         // 14
  "Albert,Leopold",          // 15
  "Margaret,Gertrude",       // 16
  "Elizabeth,Hilda",         // 17
  "Odo,Romanus",             // 18
  "Elizabeth,Barlaam",       // 19
  "Edmund,Felix",            // 20
  "Albert,Gelasius",         // 21
  "Cecilia,Philemon",        // 22
  "Clement,Columbanus",      // 23
  "Andrew,Flora",            // 24
  "Catherine,Mercurius",     // 25
  "Conrad,Siricius",         // 26
  "Virgil,Maximus",          // 27
  "James,Catherine",         // 28
  "Saturninus,Radbod",       // 29
  "Andrew",                  // 30

  // December
  "Eligius,Natalia",         // 1
  "Bibiana,Chromatius",      // 2
  "Xavier,Lucius",           // 3
  "Barbara,John",            // 4
  "Sabas,Crispina",          // 5
  "Nicholas,Dionysia",       // 6
  "Ambrose,Fara",            // 7
  "Mary,Romaric",            // 8
  "Juan,Peter",              // 9
  "Eulalia,Gregory",         // 10
  "Damasus,Daniel",          // 11
  "Jane,Vicelin",            // 12
  "Lucy,Judoc",              // 13
  "John,Spyridon",           // 14
  "Christiana,Nino",         // 15
  "Adelaide,Eusebius",       // 16
  "Lazarus,Olympias",        // 17
  "Gatian,Flannan",          // 18
  "Anastasius,Nemesius",     // 19
  "Dominic,Liberatus",       // 20
  "Peter,Thomas",            // 21
  "Francesca,Chaeremon",     // 22
  "Victoria,Dagobert",       // 23
  "Christmas Eve,Adam,Eve",  // 24
  "Christmas Day",           // 25
  "Boxing Day,Stephen",      // 26
  "John,Fabiola",            // 27
  "Innocent,Antony",         // 28
  "Thomas,David",            // 29
  "Eugene,Sabinus",          // 30
  "New Year's Eve,Sylvester" // 31
};

#endif // NAMEDAYS_EN_H
// clang-format on
