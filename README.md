# Small Giveaway Bike 1 – iOS Legacy Edition

Een kleine, eigen open-wereld stadsgame in GTA-stijl voor de **iPad 2 (A1395, iOS 9.3.5, ARMv7)**.
De game is geschreven in C en Objective-C met **OpenGL ES 2.0** (GLKit). Hij werkt volledig offline. Er zit geen webview, Metal of SwiftUI in.

> **Status (18-11-2026):**
> - **Versie 1** (stad, fiets, auto, 5 missies, menu) is op de echte iPad 2 getest met de automatische test. Resultaat: **stabiel 30 FPS** op laag, midden en hoog, laden in 0,3 s, 21-31 MB geheugen, geen crash. Zie de tabel onderaan.
> - **Versie 2** voegt politie, sterren, een health bar, 10 missies en een missiekeuzescherm toe. Hij voegt ook de **REAL NL-modus** toe: je typt een postcode en rijdt dan door de echte straten met de echte gebouwen. Deze versie is gebouwd en slaagt voor de Linux-test, maar is **nog niet op de iPad getest**. Vooral of het downloaden op iOS 9 lukt, moet de iPad nog laten zien.

## Downloads (Releases)
Na elke wijziging op `main` maakt GitHub Actions automatisch een nieuwe release (`v1.2.<buildnummer>`). Die release bevat:
- **iPad:** `SmallGiveawayBike1.ipa` (en een `.deb`)
- **Windows:** `SmallGiveawayBike1-Windows.zip`
- **Linux:** `SmallGiveawayBike1-Linux.tar.gz`
- **Android:** `SmallGiveawayBike1-Android.apk`

## v7.4.1: Schiphol bij de echte terminal + startknop

- Het Schiphol-gebied ligt nu bij de echte terminal en Schiphol Plaza. Het oude punt lag bij Schiphol-Oost, ongeveer 3 km ernaast. Het kaartpakket bevat nu de hele terminal en Schiphol-Oost.
- Op het postcodescherm staat een blauwe knop **SCHIPHOL (plane)**. Daarmee start je direct bij het vliegtuig.
- Schiphol-postcodes, zoals **1118 AX** (Schiphol Plaza), werken nu ook offline.

## v7.4.0: taxi, bus en vliegen door Europa in REAL NL (ook in VR)

Nieuw in de REAL NL-modus (Heemskerk en Beverwijk, het meegeleverde kaartpakket):

- **Taxi:** naast je startplek staat een gele taxi. Stap in en je krijgt klanten bij echte bushaltes. Rijd erheen en stop; de klant loopt naar de deur en stapt in. Breng hem naar de bestemming. Snel rijden levert fooi op.
- **Bus:** stap in de bus en kies een **echte buslijn** (65, 71, 72, 73, 74, 75, 78, beide richtingen). Je rijdt de lijn langs de echte haltes. Bij elke halte wachten mensen; stop bij de halte, dan stappen mensen uit en in. Aan het eind van de lijn krijg je een bonus en kies je een nieuwe lijn.
- **Trein naar Schiphol:** loop naar het blauwe punt bij Station Beverwijk en je reist met de trein naar **Amsterdam Airport Schiphol**. Schiphol zit nu ook in het kaartpakket, dus dit werkt offline. Bij Schiphol staat ook een blauw punt voor de terugreis.
- **Vliegtuig:** op Schiphol staat een vliegtuig. Stijg op en vlieg hoog genoeg; dan vlieg je boven **heel Europa**: Brussel, Parijs, Madrid, Rome, Wenen, Berlijn en Kopenhagen, en terug naar Schiphol. Volg de gouden lichtbundel. Elke stad levert geld op; na de laatste stad ben je terug boven Schiphol en kun je landen.
- **VR (Quest):** alles werkt ook in VR. Het buslijnmenu verschijnt als paneel en de opdrachtregel staat bovenin je beeld.
- **Bronnen:** buslijnen en haltes (c) OpenStreetMap-bijdragers (ODbL). De Europakaart is gemaakt van Natural Earth (publiek domein). Gebouwen en wegen bij Schiphol: 3D BAG en PDOK (CC BY 4.0).
- **Niet getest op de apparaten zelf.** De game bouwt op alle platforms.

## v7.3.0: Xbox 360 (gemodde console, .xex en .elf) + beeldfix webversie

De game is er nu voor een **gemodde Xbox 360 (RGH of JTAG)**, in twee pakketten. Voor geen van beide is de Microsoft-SDK gebruikt.

- **SmallGiveawayBike1-Xbox360-XEX.zip: een `default.xex`** die je start vanuit **Aurora, FreeStyle Dash, XeXMenu of het dashboard**.
  - Gemaakt met **xsdk** ([github.com/xenosworks/xsdk](https://github.com/xenosworks/xsdk), MIT-licentie). xsdk bevat geen Microsoft-code; de game draait gewoon onder de Xbox-kernel.
  - **Installeren:** kopieer de map `SmallGiveawayBike1` (met `default.xex` en de map `data`) naar de console, bijvoorbeeld via FTP naar `Hdd1:\Games\`. Start daarna `default.xex`.
  - Het geluid gaat via de geluidsdriver van de kernel. Saves komen in de map `save` naast de `.xex`, het logboek in `default.log`.
  - De `.xex` is niet ondertekend, dus hij werkt alleen op een gemodde console. Dat geldt voor alle homebrew.
- **SmallGiveawayBike1-Xbox360.zip: een `.elf` voor XeLL**, gemaakt met **libxenon** (Free60).
  - Zet `xenon.elf` en de map `SmallGiveawayBike1` in de hoofdmap van een FAT32-USB-stick.
  - Zet de 360 aan met de uitwerpknop; XeLL start de game.
- **Beeld (beide versies):** de game tekent alles met de processor, via een eigen software-renderer (SWGL, in `Render/swgl.c`). Standaard draait hij op LOW en 640x360, opgeschaald naar je tv.
- **Werkt:** controller, geluid (effecten, muziek en stemmen) en saves. REAL NL werkt met het meegeleverde kaartpakket (Den Haag).
- **Werkt niet:** online spelen, REAL NL voor andere postcodes (geen internet) en de PRO-engine/ULTRA+.
- **Niet getest op een echte 360.** Beide versies bouwen, en de software-renderer is op de pc getest met screenshots. Hoe snel het op de 360 is, moet blijken; verwacht ongeveer 10-20 fps.
- **Bugfix webversie:** het beeld was ingezoomd als de pagina tijdens het laden verborgen was, bijvoorbeeld in een ander tabblad.

## v7.2.0: webversie (speel in de browser, ook in Google Sites)

- **Nieuw: SmallGiveawayBike1-Web.zip.** Dezelfde game, omgezet naar WebAssembly + WebGL. Hij draait in de browser op de computer of telefoon van de speler: hun processor, videokaart en geheugen (tot 2 GB). Er is geen server nodig die meerekent.
- **Wat werkt in de browser:**
  - alle missies, voertuigen, winkels, je huis en ARCADE MODE;
  - **REAL NL**: de kaartservers van PDOK en 3D BAG staan browsers toe;
  - geluid en stemmen (na de eerste klik of tik, dat is een regel van browsers);
  - controllers.
- **Saves:** de voortgang wordt in de browser zelf bewaard (IndexedDB) en blijft staan als je de pagina sluit.
- **Besturing:**
  - Laptop of pc: toetsenbord en muis.
  - Telefoon of tablet: de touch-knoppen op het scherm verschijnen vanzelf.
- **Niet in de browser:**
  - **ONLINE spelen:** dat heeft een directe netwerkverbinding nodig, en die geeft een browser niet.
  - **De PRO-engine (ULTRA+ op de pc):** die heeft threads nodig.
  - Muis vastzetten (pointer lock) kan in een ingesloten Google Sites-venster geblokkeerd zijn. Gebruik dan de knop "Openen in nieuw tabblad" onderin.
- **Hosten:**
  1. Zet alle bestanden uit de zip samen op een webserver, bijvoorbeeld GitHub Pages.
  2. In Google Sites: Invoegen > Insluiten > Op URL, en plak het adres.

  Google Sites kan zelf geen bestanden zoals .wasm hosten, daarom is die webserver nodig.
- **Bugfix voor de webversie:** muisklikken kwamen een stukje te hoog of te laag uit als het venster smaller was dan 4:3.

## v7.1.1: de pc-versie loopt niet meer vast bij het laden

- **Bugfix (Windows en Linux, ULTRA+):** in v7.0.0 en v7.1.0 werden alle PRO-modellen in een keer gebouwd. Op een echte pc duurde dat 25 seconden, en al die tijd reageerde het venster niet. Windows sloot het spel dan af. Nu worden de modellen op meerdere processorkernen tegelijk gebouwd, terwijl het laadscherm gewoon doorloopt. Lege ruimte wordt bij het rekenen overgeslagen.
- **Bugfix PRO-auto's:** de voorruit van de lage sportauto's (VORTEX GT en BOLT X) werd als dak gezien en kreeg de kleur van de lak. Dat is nu weer glas.
- Voor de iPad, Android, Quest en Switch verandert er niets.

## v7.1.0 (alle platforms; PRO-modellen alleen op de pc): echte auto's en bomen + loopstijlen

- **WALK STYLE** in SETTINGS (alle platforms, ook de iPad): kies hoe je personage loopt. Er zijn 9 stijlen: **NORMAL, RELAXED, ATHLETIC, SWAGGER, CATWALK, TOUGH, SNEAK, ROBOT en ZOMBIE**. Elke stijl heeft eigen passen, knieën, armzwaai, ellebogen, houding en op-en-neer. Rennen blijft gewoon rennen. De keuze wordt bewaard.
- **PRO-auto's** (pc, ULTRA+): alle auto's worden bij het laden opnieuw opgebouwd als één vloeiende carrosserie (signed distance fields + surface nets), dus zonder losse blokken:
  - Vorm: een aflopende motorkap, een cabine met schuine voor- en achterruit en een smallere bovenkant (tumblehome), uitgesneden wielkasten met een donkere binnenkant, en geïntegreerde bumpers.
  - Ruiten en stijlen: echte ruiten met A-, B- en C-stijlen en rubberranden.
  - Verlichting: koplampen met chroomrand, richtingaanwijzers en achterlichten.
  - Afwerking:
    - Een grille met lamellen.
    - Kentekens, deurgrepen, deurnaden en een motorkapnaad.
    - Spiegels met spiegelglas.
  - Per model:
    - RHINO V8: luchthapper en dubbele uitlaat.
    - VORTEX GT: brede achterspatborden (fastback).
    - BOLT X: wigvorm met vleugel.
    - Politie: zwart-wit met een zwaailichtbalk.
    - Taxi: bord op het dak.
  - Wielen met bandprofiel en remschijf.
- **PRO-bomen** (pc, ULTRA+): echte bomen in plaats van blokken en kegels. Er zijn drie soorten:
  - **loofbomen:** stam met wortelvoet en takken, een bolle kruin van bladerclusters, en reliëf van blaadjes in verschillende groentinten;
  - **dennen:** gelaagd, met naaldstructuur;
  - **populieren:** smal en hoog.

  Ze vangen licht, werpen schaduw en krijgen SSAO. Dichtbij worden ze met veel detail getekend, ver weg met minder.
- Mensen: ogen iets meer open.
- **Eerlijk:**
  - "100x" kan ik niet letterlijk meten. Wel zijn de auto's nu één echte carrosserie in plaats van samengevoegde blokken, en de bomen echte 3D-bomen.
  - Motoren en fietsen houden hun bestaande (al ronde) modellen. Die hebben wel bandprofiel en remschijven in ULTRA+.
  - Gebouwen zijn nog de bestaande modellen, met reliëf in de muren.

## v7.0.0 (pc: Windows en Linux): de PRO-engine

Kies **ULTRA+** in SETTINGS en start de game opnieuw. Op Windows en Linux draait de game dan op de nieuwe **PRO-engine**. Android, Quest en Switch houden de huidige engine (met ULTRA+). De iPad krijgt deze versie niet.

**Nieuwe nabewerking van het beeld**, zoals in moderne games:
- **SSAO** (screen-space ambient occlusion): echte schaduw in hoeken, onder auto's, tussen gebouwen en in plooien. Berekend uit een extra dieptepass vanuit de camera.
- **Bloom:** zon, lampen, neon en glimmende lak gloeien over.
- **Zonnestralen (godrays):** bij laaghangende zon vallen er stralen langs gebouwen en bomen.
- **FXAA:** gladde randen.
- **Afwerking:** vignet, kleurcorrectie en een fijne filmkorrel.

**Nieuwe mensen (PRO-mensen):** elk personage wordt bij het laden opnieuw opgebouwd als organisch 3D-model. Het model komt uit signed distance fields, vloeiend samengevoegde vormen omgezet met *surface nets*, met tienduizenden driehoeken per persoon:
- **Gezicht:** schedel, kaak, kin, jukbeenderen, wenkbrauwboog, neus met neusvleugels en neusgaten, boven- en onderlip met mondspleet, oogkassen, boven- en onderoogleden, oren met oorschelp.
- **Ogen en gezichtsdetails:** echte oogbollen met iris (vier kleuren), pupil en glans, plus wenkbrauwen, wimpers en blosjes.
- **Haar:** 8 kapsels (kort, lang tot de schouders, opgeschoren, krullen, paardenstaart, bob, kaal, pet) en baarden. Het haar heeft lokken en strengen in de shader.
- **Lichaam:**
  - Echte vormen voor mannen en vrouwen, slank tot stevig.
  - Spieren (borst, schouders, rug, biceps, triceps, dijen, kuiten).
  - Handen met vier vingers met kootjes, een duim en nagels.
- **Kleding:**
  - Plooien in shirt en broek, een kraag, een V-hals of lange mouwen, een riem met gesp en een gulp.
  - Schoenen met zool en veters.
  - Logo van de speler; agentenpenning en knopen.
- **Belichting in de plooien:** zachte schaduw in de plooien, zoals in de oksel, onder de neus en in het oor (SDF-ambient occlusion per hoekpunt).

**Reliëf (normal mapping):** asfalt, bakstenen (voegen liggen echt dieper), stoeptegels (voegen), dakpannen en gras hebben nu reliëf dat het licht vangt, zonder textures te downloaden.

**Eerlijk:**
- Alles wordt in code gemaakt. Er zijn geen gedownloade modellen of textures, dus ook geen licentieproblemen.
- De mensen lijken veel meer op echte mensen dan eerst, maar het zijn geen 3D-scans. Ze bewegen ook nog met het bestaande skelet (stijve delen), niet met vervormende huid.
- Auto's houden hun vorm uit v6.2.0 en krijgen het nieuwe licht, de reflecties, SSAO en bloom.
- ULTRA+ op de PRO-engine vraagt een redelijke videokaart. Het laden duurt een paar seconden langer, omdat de mensen dan worden opgebouwd.

## v6.2.1 (alle platforms, ook de iPad): motoren in BLOCK CUSTOMS

- **Bugfix:** met een gekochte motor kon je BLOCK CUSTOMS niet in, want het menu ging alleen open voor auto's. Nu werkt het ook met motoren. Voor een motor zijn ENGINE, HANDLING, NEON en WINGS + JET beschikbaar. Lak en spoiler zijn alleen voor auto's.

## v6.2.0 (niet voor de iPad): ULTRA+ – EXTREME PHOTOREALISM

Nieuwe kwaliteitsstand **ULTRA+** in SETTINGS, boven ULTRA. Kies hem en start de game opnieuw: de extra geometrie wordt bij het laden gebouwd. De iPad krijgt dit niet, want de iPad 2 kan het niet aan.

**Wat ULTRA+ echt doet:**
- **Nieuwe materialen** (ook in HIGH en ULTRA):
  - **Huid:** kleurvariatie, zachte glans, en licht dat om de randen loopt (een benadering van subsurface scattering, met een rode gloed bij tegenlicht). In ULTRA+ ook porien.
  - **Stof:** weefselstructuur, draden en een zachte glans aan de rand.
  - **Haar:** strengenstructuur met glans.
  - **Rubber:** banden en bumpers zijn mat rubber in plaats van glimmend.
- **Belichting en shaders:**
  - Natuurkundige glans (GGX + Fresnel) op alles.
  - Metallic autolak met glinsterende flakes en een extra blanke laklaag (clearcoat).
  - Lak, glas en plassen weerspiegelen nu een stad met gebouwen en, 's nachts, verlichte ramen. Eerder weerspiegelden ze alleen de lucht.
  - Zachte schaduwranden (16 monsters per pixel in plaats van 4), scherpere schaduwen dichtbij.
  - Contactschaduw bij de grond (ambient occlusion-benadering).
  - Licht van de lucht plus licht dat van de grond terugkaatst.
  - Filmische tonemapping en kleurcorrectie, zoals in moderne games.
  - Schaduwen gaan in ULTRA+ niet meer automatisch uit als het spel trager wordt.
- **Meer geometrie (echt meer hoekpunten, niet alleen textures):**
  - Ronde vormen hebben veel meer segmenten (2,6x in plaats van 1,8x bij ULTRA).
  - Ledematen en buizen zijn twee keer zo rond.
  - **Gezichten:** iris in vier kleuren met pupil en lichtpuntje, oogleden, wimpers, boven- en onderlip, neusgaten, jukbeenderen en kin.
  - **Handen:** vier losse vingers met twee kootjes.
  - **Wielen** (auto's, motoren, fietsen): ronder (40 in plaats van 18 segmenten), bandprofiel met noppen, remschijf en rode remklauw.
- **Verder kijken:** draw distance 380 m (ULTRA 260 m), meer voetgangers, 8x anti-aliasing (MSAA) op de pc.

**Eerlijk: wat nog niet kan.** Deze game tekent alles zelf met OpenGL ES 2.0 en bouwt alle modellen uit code, zodat hij ook op oude hardware draait. Daardoor zitten er een paar dingen nog **niet** in:
- Echte 3D-scans van mensen en auto's.
- Losse haarstrengen.
- Bewegende kleding.
- Doorzichtige ramen met een interieur erachter.
- Ray tracing, echte global illumination, screen-space reflections en texture maps (normal-, roughness- of albedo-maps).

Daarvoor zou de game een nieuwe engine nodig hebben (bijvoorbeeld OpenGL 3+/Vulkan met een model- en texturepipeline) plus gelicenseerde 3D-modellen van honderden MB. Dat werkt niet meer op de Switch, de Quest en Android-telefoons. De vergelijking hierboven is dus geen fotorealisme op het niveau van GTA V/VI. Het is wel de beste stap die binnen deze engine kan.

## v6.1.1 (alle platforms, ook de iPad): bugfixes

- **Bugfix (ook iPad):** in v6.1.0 schreef het geld op de stoep in de grotere stad buiten zijn lijst in het geheugen. Dat kon rare fouten of een crash geven. Dit is opgelost.
- **Bugfix (ook iPad):** door de grotere stad konden de rode auto (JOYRIDE RETURN) en geparkeerde voertuigen in de oude stad ontbreken. De oude stad wordt nu weer als eerste gebouwd, dus alles staat weer op zijn plek.
- **Bugfix:** als je van een gespawnde vliegende motor (ARCADE MENU) afstapte, werkte de W-toets niet meer om te lopen. W telde nog als gas. Dat is opgelost. Ook het motorgeluid hoort nu weer bij het voertuig waar je in zit.
- **Bugfix echte physics (REAL):** je reed tijdens het rijden door bomen, lantaarnpalen, borden en je huis heen. Nu bots je overal tegen, net als bij de oude rijphysics.
- **Bugfix VEHICLE PHYSICS:** de instelling sprong na het laden van het spel, arcade starten/stoppen of een ander slot kiezen stilletjes terug naar OLD, terwijl SETTINGS nog REAL liet zien. Nu geldt altijd wat in SETTINGS staat.

## v6.1.0 (alle platforms, ook de iPad): 4x grotere stad, WINGS + JET en arcade-vliegen

- **De stad is 4x zo groot:** 14 x 14 blokken (796 m) in plaats van 7 x 7 (404 m). De oude stad ligt linksboven, daaromheen liggen nieuwe wijken met winkelstraten, kantoren, parken en buitenwijken. Je huis en BLOCK SPRAY liggen nu midden in de stad.
- **Winkels zijn meer verspreid:** de sportschool, DRIP en BLING zitten nu in de nieuwe wijken. De minimap en de grote kaart zijn scherper (512 px).
- **8 nieuwe missies (30 in totaal)** in de nieuwe wijken: EAST SIDE EXPRESS, HIGHWAY KING, SOUTH SIDE PIZZA, NEW TOWN MARATHON, BLING BLING ROBBERY, CROSSTOWN TAXI, FAR EAST FUGITIVE en GRAND TOUR XL. Ze gaan open zodra je WELCOME RIDE hebt gehaald.
- **BLOCK CUSTOMS: WINGS + JET** ($25.000). Je auto of motor krijgt vleugels en een jet en kan vliegen. Dit wordt in je garage opgeslagen. Uitzetten is gratis.
- **Vliegen gaat nu arcade-stijl, zonder rare physics.** Op de grond rijd je gewoon. Met UP/DOWN (R/F, PageUp/PageDown, RB/LB of de UP/DOWN-knoppen op het scherm) stijg en daal je. Laat je los, dan blijf je zweven. Met gas vlieg je vooruit en met sturen draai je. Het voertuig helt mee in de bocht.
- De physics-schansen naast de stad zijn weg, want daar liggen nu de nieuwe wijken.
- **iPad:** geen HQ-shaders en schaduwen (te zwaar voor de iPad 2). Kwaliteit blijft LOW/MEDIUM/HIGH. Op de andere platforms blijft ULTRA (HQ-shaders) een optie in SETTINGS.

## v6.0.6 (niet voor de iPad): ARCADE MODE

- **PHYSICS MODE is weg.** Daarvoor in de plaats komt **ARCADE MODE** (menu rechtsboven):
  - **Oneindig geld.**
  - **Pauze → ARCADE MENU:** spawn **elk voertuig**: City car, Taxi, Politieauto, alle dealer-auto's, de motoren en de Giveaway Bike. Elk voertuig kan ook als **vliegende variant** (FLYING: ON).
  - Nieuw: de **SKY RIDER**, een vliegende motor die zweeft en vliegt (UP/DOWN om te stijgen en dalen, gas = jet).
  - **INVINCIBLE ON/OFF:** onkwetsbaar.
  - **PLAY REAL NL:** speel arcade in de echte NL-kaart.
  - Je normale opgeslagen spel blijft onaangeroerd. Via MAIN MENU kom je terug in je echte voortgang.
- **Bugfix:** je voertuig verdween als je via het pauzemenu SETTINGS opende, bijvoorbeeld om VEHICLE PHYSICS om te zetten. Dat gebeurt niet meer.

## v6.0.5 (niet voor de iPad): oude rijphysics terug, met een instelling

- Standaard rijden auto's, motoren en fietsen weer met de **oude (arcade) rijphysics**, zoals voor v6.0.4.
- Nieuwe instelling **VEHICLE PHYSICS** in SETTINGS (ook vanuit het pauzemenu, dus in het normale spel, de echte NL-kaart en de PHYSICS MODE):
  - **OLD (ARCADE):** de vertrouwde besturing.
  - **REAL:** vering, schansen, kantelen en over de kop slaan.
- Vliegende voertuigen uit de PHYSICS MODE gebruiken altijd REAL, want vliegen kan alleen met echte physics.

## v6.0.4 (niet voor de iPad): physics met de echte voertuigen

- **Physics in het normale spel:** je eigen auto, motor of fiets rijdt nu met echte physics.
  - Vering, springen over schansen, kantelen en over de kop slaan.
  - Harde klappen geven schade.
  - Lig je op je kop, dan zet het spel je na een paar seconden weer rechtop.
  - Een motor of fiets helt in de bocht en blijft zelf in balans.
  - Driften met de handrem werkt nog steeds.
- **PHYSICS MODE** (menu rechtsboven) is nu een **voertuigkeuze**: City car, Taxi, Politieauto, de vier dealer-auto's, de twee motoren en de Giveaway Bike.
  - Met **FLYING: ON** krijgt het voertuig vleugels en een jet. UP/DOWN laat je stijgen en dalen; loslaat je in de lucht, dan zweef je.
  - Rijden kan bij de schansen naast de stad of in de echte NL-kaart.
- De blokjes-editor is weg.

## v6.0.1 (niet voor de iPad): PHYSICS-modus, driften, ULTRA

Deze versie is voor Windows, Linux, Android, Meta Quest en Nintendo Switch. De iPad blijft op v6.0.0.

- **Driften:** houd in een auto **springen** ingedrukt (SPACE / A / DRIFT-knop) als handrem. De achterkant breekt uit en je glijdt door de bocht. Een drift van meer dan 2 seconden levert geld op. Hard door de bocht glijdt de auto ook een beetje.
- **PHYSICS MODE** (knop rechtsboven in het menu):
  - **Bouwscherm:** zet je eigen voertuig in elkaar op een raster van 7 × 9 vakjes en 3 lagen hoog. Onderdelen: **chassisblok**, **stoel** (verplicht, daar zit jij), **motor** (drijft de wielen aan), **wiel**, **vleugel** (lift) en **jet** (stuwkracht).
  - **Echte rigid-body-physics:** zwaartekracht, massa en traagheid per onderdeel, wielen met vering en bandengrip (driften met de handrem), lift en weerstand van vleugels (vliegen met de stick), jets en luchtweerstand.
  - **Crashphysics:** bij een harde klap breken onderdelen af en vliegen als brokstukken weg. Breekt je stoel, dan is het voertuig kapot.
  - **Rijden:** op een **testterrein met schansen** naast de stad (de hele stad is ook vrij te verkennen), of in de **echte NL-kaart**.
  - **Knoppen:** gas/rem, springen = handrem, RUN = boost, ENTER = opnieuw rechtop zetten of een nieuw voertuig, SWITCH (Q / X) = terug naar het bouwscherm.
- **ULTRA-kwaliteit:** schaduwkaart 4096 × 4096 over een groter gebied, nog gladdere modellen, verder zicht, meer verkeer en voetgangers, en MSAA 8x op de pc.

## v5.5.0: grote kwaliteitsupgrade + echte huizen in de NL-kaart

**Echte NL-kaart:** de huizen komen nu echt overeen met de werkelijkheid. Alle data komt van 3D BAG (TU Delft).
- **Hoge kwaliteit:** de echte dakvlakken uit 3D BAG LoD 2.2, met de echte helling en richting van elk dak. Je ziet schuine daken, dakkapellen, hoogteverschillen en rijtjeshuizen precies zoals ze zijn. Muren tussen huizen die tegen elkaar staan worden weggelaten.
- **Lage en middelste kwaliteit** (zoals de iPad 2): echte plattegrond en hoogte, en bij schuine daken een schilddak tot de echte nokhoogte. Dat is lichter.
- **Gevelkleur per bouwjaar:** donkere baksteen voor 1930, oranje baksteen tot 1960, gele steen en beton tot 1985, en lichter of modern daarna.
- **Ramen en deuren:** ramen met witte kozijnen en voordeuren. Platte daken hebben een dakrand.
- Online wordt altijd de nieuwe gebouwdata gebruikt. Het meegeleverde kaartpakket dient alleen als reserve als je offline bent.

**Verzonnen stad en auto's:**
- **Midden:** kozijnen om de ramen, een plint onderaan de gevels, en deuren met kozijn en stoep.
- **Hoog:** daarbovenop vensterbanken, raamstijlen, lijsten tussen de verdiepingen, balkons, dakgoten, luifels boven voordeuren en gladdere modellen. Kies kwaliteit Hoog en start het spel opnieuw.
- **Auto's:** deurnaden, handgrepen, sierlijsten, ruitenwissers en een antenne.

## v5.2.0: overval-fix (alle platforms)

- De kassa van de GIVEAWAY MART kun je alleen nog overvallen met een **wapen in je hand**.
- Na een overval moet de kassa **3 minuten** vollopen. In- en uitlopen zet de timer niet terug, en afsluiten en opnieuw starten ook niet.
- Rechtsboven zie je de timer aftellen ("MART REFILL 2:35"). De marker bij de kassa is grijs zolang hij nog leeg is.
- Nieuw in de release: de Nintendo Switch-versie (`SmallGiveawayBike1.nro`).

## v5.0.0: Meta Quest (VR)

Er is nu een aparte VR-versie voor de Meta Quest 2, 3, 3S en Pro: `SmallGiveawayBike1-Quest.apk`. Die zet je er met sideloaden op (ontwikkelaarsmodus + SideQuest of `adb install`). De app heet "Giveaway Bike VR" en staat onder Onbekende bronnen.

- **Third person (standaard):** je kijkt vanaf de gewone volgcamera achter je personage. Met je hoofd kijk je vrij rond en de rechterstick draait de camera.
- **First person:** je zit in het hoofd van je personage. Je handen volgen de controllers en je wapen zit in je rechterhand: je richt en schiet met je hand, en de trekker trilt bij elk schot. In auto's en op de fiets zit je op de bestuurdersplek. De rechterstick draait je in stappen van 30 graden.
- **Wisselen** tussen first en third person: druk de rechterstick in.
- **Knoppen:**
  - Linkerstick: lopen of sturen.
  - A: springen.
  - B: rennen.
  - X: wapen wisselen.
  - Y: in- of uitstappen.
  - Rechtertrekker: schieten of gas.
  - Linkertrekker: remmen.
  - Linkerstick indrukken: kaart.
  - Menuknop: pauze.
- **Menu's en winkels** zweven als scherm voor je. Je wijst met de laser van je rechtercontroller en klikt met de trekker (of A).
- De HUD (geld, kaart, ondertitels) zweeft voor je ogen. Stemmen, muziek en geluid werken gewoon.

## v4.5.0: stemmen en cutscenes

- **Cutscenes voor elke missie:** voordat een missie begint, staat je contact voor je en vertelt hij of zij de opdracht. Je ziet zwarte filmbalken, camerashots over de schouder en ondertitels. Tik (of druk op spring/actie) om over te slaan.
- **Personages met een eigen stem:** de Giveaway Guy, Mama Rosa, Coach Dre, Rico, Big T, Nina, de politie, de verkopers en jijzelf.
- **Tijdens de missies:** je contact praat mee bij belangrijke checkpoints, bij het alarm, als de kluis open is, en bij gehaald of mislukt.
- **Losse stemmen in de stad:**
  - Je zegt iets bij instappen, als de politie komt of je ze kwijt bent, bij gearresteerd worden en als je geld oppakt.
  - Voetgangers roepen als er geschoten wordt.
  - Verkopers groeten je als je binnenkomt.
  - Bij de overval van de GIVEAWAY MART zeg je "Empty the register!" en de kassamedewerker reageert.
- Alle gesproken tekst staat ook als ondertitel in beeld. De muziek gaat zachter als er iemand praat.
- De stemmen zijn lokaal gemaakt met Kokoro TTS (`tools/make_voices.py`).

## v4.0.0: winkels van binnen + GIVEAWAY MART

- Je loopt nu echt naar binnen in de winkels: BLOCK ARMS (wapens), GIVEAWAY BURGER, BLOCK GYM, DRIP en BLING. Loop door de deur-marker en je staat in de winkel.
- Binnen staat een verkoper achter de toonbank. Loop naar de gekleurde marker bij de toonbank, dan opent het winkelmenu. Met de groene marker bij de deur ga je weer naar buiten.
- Nieuw: de **GIVEAWAY MART**, een supermarkt met schappen, koelingen, groente en fruit en een kassa. Op de kaart is het de groene stip met een $.
- Je kunt de kassa van de GIVEAWAY MART elk moment overvallen: loop naar de rode marker bij de kassa en je krijgt **$10.000** en 2 politiesterren. De kassa vult zich weer als je de winkel uitloopt en opnieuw naar binnen gaat.
- Binnen kan de politie je niet arresteren, maar ze wachten buiten bij de deur.
- BLOCK SPRAY blijft een drive-in.

## Android-versie
Dit is dezelfde game voor Android-telefoons en -tablets (Android 5.0 of nieuwer, ARM 32- en 64-bit). Hij is gebouwd met SDL2 en OpenGL ES 2, net als op de iPad.
- **Installeren:** download de `.apk` uit de release op je telefoon en open hem. Android vraagt dan om **installeren uit onbekende bronnen** toe te staan.
- **Besturing:** dezelfde touch-knoppen als op de iPad. Een Bluetooth- of USB-controller werkt ook, net als op de pc, inclusief PS4- en Xbox-controllers. De **terug-knop** van Android werkt als pauze/terug.
- **Beeld:** breedbeeld (16:9, 20:9 enzovoort) vult het hele scherm. Je ziet dan meer van de stad opzij; de menu's staan in het midden.
- **Opslag:** in de app zelf. Verwijder je de app, dan ben je je saves kwijt.
- **Online en REAL NL** werken ook, via wifi of mobiel internet.

## Breedbeeld (16:9) op Windows, Linux en Android
- De game werkt nu op elk breed scherm. Het venster op de pc start als **1280x720 (16:9)**. Je kunt het vergroten, of met **F11** volledig scherm maken.
- In het spel zie je meer van de stad opzij. De knoppen, de minikaart en het geld staan aan de randen van het scherm.
- De menu's en winkels zijn gemaakt voor 4:3. Ze staan in het midden, en de achtergrond loopt door tot de rand.
- Op de iPad (4:3) verandert er niets.

## Linux-versie
Dit is de 64-bit versie van dezelfde game, gebouwd met SDL2 en OpenGL.
- **Eenmalig installeren:** `sudo apt install libsdl2-2.0-0 libsdl2-mixer-2.0-0 libcurl4`
- **Starten:** pak het bestand uit met `tar xzf SmallGiveawayBike1-Linux.tar.gz` en start daarna `./SmallGiveawayBike1`.
- **Besturing:** hetzelfde als op Windows.
- **Opslag:** `~/.local/share/SmallGiveawayBike1`

## Windows-versie
Er is ook een **Windows-versie** (64-bit), met dezelfde game en alle onderdelen: de stad, de missies, de politie, wapens, auto's, REAL NL met Heemskerk + Beverwijk, streaming en downloads, muziek en geluid.

**Installeren:** download `SmallGiveawayBike1-Windows.zip` (zie Releases), pak de zip uit en start `SmallGiveawayBike1.exe`. De map `data` en de twee `.dll`-bestanden moeten naast de exe blijven staan.

**Besturing:**

| Toets | Wat |
|---|---|
| W A S D of pijltjes | lopen; in een voertuig: W gas, S rem/achteruit, A/D sturen |
| Muis | rondkijken (in het spel wordt de muis vastgehouden; Esc geeft hem terug) |
| Linkermuisknop | schieten |
| Spatie | springen |
| E of F | in- en uitstappen |
| Q | ander wapen |
| M of Tab | grote kaart (slepen = schuiven, scrollwiel = zoomen) |
| Esc | pauze / terug |
| F11 | volledig scherm |

Menu's bedien je met de muis. Een postcode typ je op het toetsenbord.

**Opslag:** voortgang, instellingen en downloads staan in `%APPDATA%\SmallGiveawayBike1`. Daar staat ook `log.txt`, handig als er iets misgaat.

**Hoe hij gebouwd is:** de Windows-versie gebruikt dezelfde C-code, met SDL2 (venster, invoer), SDL2_mixer (geluid), desktop-OpenGL 2.1 en WinHTTP (kaartdata). Hij wordt gebouwd in GitHub Actions met MinGW (`Win/`, job "Windows-versie").

**Getest op een Windows 11-pc (AMD Radeon):** de volledige automatische test liep goed:
- de stad, de missies, de politie en de overval
- de autodealer en BLOCK CUSTOMS
- REAL NL: ingebouwd, online via internet, downloaden en offline spelen
- gemiddeld 60 FPS

## Bestanden
| Wat | Waar |
|---|---|
| De app | `SmallGiveawayBike1.ipa` |
| Logo (origineel van de gebruiker) | `assets/logo_source.jpg` |
| Uitgeknipt logo, achtergrond, iconen | `Resources/` (gemaakt met `tools/make_assets.py`) |
| Engine en spel (C) | `Game/` (wiskunde, meshes, stad, modellen, spellogica) |
| Renderer, menu's, HUD, besturing | `Render/` |
| iOS-schil (GLKit, touch, opslag) | `App/` |
| Linux-testopstelling | `Tests/preview_linux.c`, `tools/linux_assets.py` |
| iPad-test | `tools/ipad_test.py` |
| Techniekonderzoek (fase 1) | `docs/TECHNIEK.md` |
| Bouwen | `.github/workflows/build.yml` (iOS-app, Windows-, Linux- en Android-versie en Linux-test) |
| Android | `Android/` (Gradle, ndk-build, manifest, `SGBActivity.java`) + `Win/main_win.c` met `__ANDROID__` |
| Windows-versie | `Win/` (SDL2, toetsenbord/muis, WinHTTP) |

## Installeren
```
py -3.12 tools/ipad_test.py install SmallGiveawayBike1.ipa
```
Hiervoor gebruikt het script de bestaande `iPadInstaller`. Op de iPad moeten Phœnix (jailbreak) en AppSync Unified actief zijn. De app heet op het beginscherm **Giveaway Bike**.

## Wat zit erin
- **Intro en menu:** het logo komt in beeld vanuit zwart. Daarna verschijnt de steeg-achtergrond, met een flikkerende lamp, zwevende stofjes en een zachte rode gloed. Onderaan staat een laadbalk die soepel meeloopt, met tips. Daarna volgt het hoofdmenu **PLAY / SETTINGS / CREDITS** in dezelfde stijl.
- **De stad** (404 x 404 m, 7 x 7 blokken) heeft wegen met kruispunten, zebrapaden en middenstrepen. Er zijn flats en kantoren met verlichte ramen, winkelstraten met luifels (waaronder een pizzeria), steegjes met containers en graffiti, een buitenwijk met huizen, tuinen en hekken, parken met vijver en podium, parkeerplaatsen, een garage met tankstation en een plein met het gouden Giveaway Bike-standbeeld. Rondom de stad staan een bomenrand en een hek.
- **Lopen en springen.** Je kunt **fietsen** en **autorijden**, en in- en uitstappen met de knop RIDE/DRIVE/EXIT. Je kunt ook een auto uit het verkeer pakken: de bestuurder loopt dan weg.
- **Voetgangers** lopen over de stoep, springen opzij voor voertuigen en vallen om als je ze raakt (geen geweld). Het **verkeer** rijdt op rijstroken, slaat af op kruispunten en remt voor obstakels.
- **19 missies**: je start ze alleen via het **missiekeuzescherm** (MISSIONS in het hoofdmenu of het pauzemenu); in de stad staan geen missie-cirkels meer. Daar sta je meteen op de goede plek en zit je zo nodig al op een fiets of in een auto:
  Welcome Ride ($100), Pizza Panic ($250), Street Sprint ($300), Joyride Return ($400), The Big Giveaway ($750), Park Run (te voet, $200), Taxi Rush ($350), Alley Shortcut ($350), Cop Dodge ($400) en Grand Tour ($500).
  Nieuw (missie 12-19):
  - NIGHT DELIVERY: pakketjes bezorgen op de fiets, $450.
  - CASH COLLECTOR: 6 geldzakken zoeken, $600.
  - DOWNTOWN DASH: te voet, $350.
  - SPEED TRAP: autorace, $700.
  - CORNER STORE STICK-UP: overval op de fietsenwinkel, wapen nodig, $1500.
  - GETAWAY DRIVER: de bankploeg wegrijden, $2500.
  - MOST WANTED: 3 sterren afschudden, $1500.
  - TOUR DE STAD: grote fietsrace, $800.

  Het missiescherm heeft nu 2 pagina's (< PREV / NEXT >).
  Speel je een missie opnieuw, dan krijg je de halve beloning.
- **Politie en sterren**: rijd je iemand aan of steel je een auto uit het verkeer, dan krijg je een ster (maximaal 3). Per ster komt er een politieauto met zwaailicht achter je aan, die ook op de minimap staat. Blijf 10 seconden ver weg van de politie, dan verlies je een ster. Sta je ongewapend (of in een auto) stil naast de politie, dan word je **BUSTED**. Met een wapen in de hand arresteren ze je niet, maar schieten ze: je betaalt een boete (10% van je geld, minstens $50) en begint opnieuw op het plein.
- **Health bar** onder je geld. Je verliest health door harde botsingen, door aangereden te worden en als de politie je ramt. Na 5 seconden zonder schade herstelt je health vanzelf. Is je health op, dan ben je **KNOCKED OUT** en begin je opnieuw op het plein.
- **PEGI 18: wapens en een bankoverval.** Alles in dezelfde blokkerige stijl, zonder bloed. Wie geraakt wordt, valt om.
  - **BLOCK ARMS** (rode marker, in de winkelstraat naast het plein): loop naar binnen en je kunt kopen:

    | Item | Prijs |
    |---|---|
    | PISTOL | $250 |
    | SMG | $900 |
    | SHOTGUN | $700 |
    | Kogels voor al je wapens | samen per pak |
    | Kogelwerend vest | $300 |

    Het vest vangt 75% van de schade op tot het op is. Je wapens, kogels en vest worden bewaard.
  - **Schieten:** de knop **FIRE** richt vanzelf (auto-aim): **eerst op politie** (agenten en politieauto's), en alleen als die er niet is op gewone mensen. In SETTINGS zet je **AUTO AIM** uit. Dan schiet je recht vooruit in de kijkrichting van de camera en raak je alleen wat precies in die lijn staat. Met **GUN** wissel je van wapen, en "FISTS" is geen wapen. Rechtsboven zie je je kogels. Schieten in de buurt van mensen, iemand raken of de politie raken geeft sterren. Mensen in de buurt rennen weg.
  - **Agenten te voet:** vanaf 2 sterren stappen er agenten (blauw uniform, pet) uit de politieauto's. Ze rennen naar je toe en schieten terug. Je kunt politieauto's ook kapotschieten; die blijven dan donker staan.
  - **De Giveaway Bank** staat aan het plein, naast het standbeeld: een stenen gebouw met zuilen en een gouden bord. Aan de achterkant zit de kluisdeur, met een rode alarmlamp.
  - **Missie 11: THE BIG HEIST** ($5000, je hebt een wapen nodig):
    1. Ga naar de kluisdeur achter de bank en blijf 15 seconden staan terwijl de kluis wordt opengeboord. Bovenin zie je een balk. Het alarm gaat meteen af, met 3 sterren, en de politie komt, ook te voet.
    2. Schud de politie af en breng het geld naar de garage, je schuilplaats.
- **Auto's kopen en tunen.**
  - **GIVEAWAY MOTORS** is een autodealer met een oranje marker. Hij staat op het terrein links van de winkelstraat, met 3 auto's in de etalage. Loop erin en je kunt kopen:

    | Auto | Prijs | Topsnelheid |
    |---|---|---|
    | CITY HATCH | $1.500 | 68 km/h |
    | RHINO V8 (muscle car) | $6.000 | 90 km/h |
    | VORTEX GT (sportwagen) | $9.000 | 100 km/h |
    | BOLT X (supercar) | $20.000 | 122 km/h |
    | STREET 600 (motor) | $4.500 | 97 km/h |
    | DRAGON 1000R (superbike) | $14.000 | 130 km/h |

    Motoren tellen bij missies als motorvoertuig (net als een auto) en niet als fiets. Bij BLOCK CUSTOMS kun je ze niet aanpassen.

    Gekochte auto's zijn van jou. Ze worden bewaard en staan op het terrein van de dealer. Er passen maximaal 4 in je garage.
  - **BLOCK CUSTOMS** heeft een blauwe marker en is de linker deur van de garage bij het tankstation. Rijd er langzaam in met een auto en je kunt aanpassen:

    | Onderdeel | Prijs | Wat het doet |
    |---|---|---|
    | Lak | $200 | 10 kleuren |
    | Motor | $1.000 / $2.500 / $5.000 (3 niveaus) | +8% topsnelheid en +15% acceleratie per niveau |
    | Handling | $800 / $1.600 / $3.200 (3 niveaus) | beter sturen en remmen |
    | Neon onder de auto | $500 | 5 kleuren |
    | Spoiler | $400 | |

    Op je eigen auto blijft alles bewaard. In de test haalde de BOLT X 123 km/h, en na de motor op niveau 3 153 km/h.
- **Muziek en geluid.**
  - Tijdens het spelen draait je eigen nummer "Boulevard Drift" (`Resources/music.mp3`) in een lus. In het hoofdmenu staat de muziek stil.
  - **Geluidseffecten**, allemaal zelf gemaakt met synthese (`tools/make_sounds.py`, geen samples van anderen):
    - schoten (pistool, SMG, shotgun), een leeg magazijn, en de schoten van de politie
    - een sirene die harder klinkt naarmate de politie dichterbij komt
    - mensen die gillen als ze geraakt of aangereden worden, of wegrennen
    - de motor (toonhoogte en volume volgen je snelheid) en het tikken van de fietsketting
    - botsingen, in- en uitstappen, springen en geld oppakken
    - checkpoints, missie geslaagd of mislukt, BUSTED en KNOCKED OUT
    - het bankalarm, de kassa bij aankopen en menuklikjes
  - Geluiden verder weg klinken zachter.
  - In SETTINGS zet je **MUSIC** en **SOUND EFFECTS** los aan of uit.
  - De app gebruikt de iOS-audiomodus "ambient". Daardoor hoor je niets als de iPad op stil staat (schakelaar of bedieningspaneel), en loopt eventuele andere muziek gewoon door.
- **REAL NL (aparte modus, knop in het hoofdmenu):** rijd door het echte Nederland.
  - **Ingebouwd en offline: heel Heemskerk en Beverwijk**, inclusief Wijk aan Zee, de duinen en het strand. Dat zijn 58.107 gebouwen met hun echte hoogte (3D BAG), alle wegen met straatnamen, water, groen en 1.897 postcodes, samen maar 2 MB in de app (`Resources/nl_hb.pak`). Je start via de knoppen rechts (Beverwijk centrum, de stations, Heemskerk centrum, Wijk aan Zee, de Bazaar) of je typt een postcode uit die gemeentes. Daar is geen internet voor nodig.
  - **Streaming terwijl je rijdt:** de wereld bestaat uit tegels van 250 × 250 m. Rondom je liggen er altijd 3 × 3 klaar. Komt er een nieuwe tegel in beeld, dan laadt een achtergrond-thread die, zodat het spel niet hapert. Binnen Heemskerk/Beverwijk komt de tegel uit de ingebouwde kaart. Daarbuiten komt hij uit je downloads, of anders van internet (3D BAG en PDOK), en wordt hij daarna bewaard. Zonder internet zie je buiten de regio "NO MAP DATA HERE".
  - **Andere postcodes:** typ een postcode en tik op PLAY. Je gaat erheen en het land laadt bij terwijl je rijdt.
  - **Downloadmodus:** DOWNLOAD bewaart een gebied van 1,25 × 1,25 km (25 tegels) rond een postcode. Groningen was zo bijvoorbeeld 162 kB. Dat gebeurt op de achtergrond, met een wachtrij, en daarna kun je het offline spelen. Rechts staat de lijst met gedownloade gebieden: tik om te spelen, of tik op X en dan op ? om te verwijderen.
  - **Grote kaart:** tik op de minimap. Je kunt slepen, in- en uitzoomen met + en −, en met ME terug naar jezelf. In REAL NL tik je een plek aan en ga je er met **GO HERE** meteen heen. Heemskerk en Beverwijk staan er helemaal op; tegels die je elders hebt bezocht, komen er vanzelf bij. In de verzonnen stad toont de grote kaart de hele stad.

  De onderdelen die de bouw en de bronvermelding vastleggen:
  - `tools/build_region_pack.py` maakt het pakket opnieuw (op de pc, met internet).
  - Bronvermelding: 3D BAG (TU Delft / 3DGI), BAG en TOP10NL (Kadaster, PDOK), gemeentegrenzen en postcodes (PDOK). Alles valt onder CC BY 4.0.
  - iOS 9 kent de rootcertificaten van 3D BAG niet. Daarom zitten ISRG Root X1/X2 en DigiCert Global Root G2 in de app als **extra** vertrouwensanker; de normale controle blijft aan. Lukt 3D BAG toch niet, dan valt de app terug op PDOK BAG met geschatte hoogtes.
- **Controllers (Bluetooth of bedraad), op alle platformen:**
  - Op de **iPad** werken MFi-controllers (iOS 9). Koppel ze via Instellingen > Bluetooth, of sluit ze aan.
  - Op **Windows en Linux** werken Xbox-, PlayStation- en Switch Pro-controllers en andere SDL-gamepads.
  - De linker stick is om te lopen en te sturen, de rechter stick voor de camera. Standaard zijn de knoppen:
    - A = springen, Y = in- en uitstappen, B = rennen, X = ander wapen
    - RT = schieten of gas, LT = remmen
    - BACK = kaart, START = pauze
  - In menu's stuur je met de linker stick een cursor: A = tikken, B = terug, RB = snellere cursor.
  - Met een controller verdwijnen de touch-knoppen. Raak je het scherm aan, dan komen ze terug.
  - **CONTROLS** (in Settings, rechtsboven): stel elke knop zelf in. Op de pc kun je daar ook alle toetsen instellen; dubbele toetsen worden omgewisseld. RESET DEFAULTS zet alles terug.
- **Opslagslots:** PLAY opent een keuzescherm met 3 slots.
  - Per slot zie je je geld, hoeveel missies je gehaald hebt en hoe groot je huis is.
  - Een leeg slot start een nieuw spel. DELETE wist een slot; daarvoor tik je twee keer.
  - Een oude save, van voor de slots, staat automatisch in slot 1.
  - Instellingen gelden voor alle slots samen.
- **Missies op volgorde:** je begint met missie 1. De volgende missie gaat pas open als je de vorige gehaald hebt. Gehaalde missies kun je altijd opnieuw spelen.
- **Winkels in de stad** (elk met een eigen icoontje op de kaart; loop in de gekleurde ring):
  - **GIVEAWAY BURGER** (oranje): eten en drinken, van $20 tot $150. Dat geeft gezondheid, uithoudingsvermogen en een ENERGY-boost, waarmee je een tijdje rent zonder moe te worden.
  - **BLOCK GYM** (lichtblauw): voorgoed trainen.
    - **CARDIO:** je maximale uithoudingsvermogen gaat van 100 naar 130, 165 en 200.
    - **TOUGHNESS:** je krijgt 10, 20 of 30% minder schade.
    - Een personal trainer geeft je direct een energie-boost.
  - **DRIP** (roze): 7 outfits om je speler een andere look te geven. Wat je eenmaal gekocht hebt, kun je gratis wisselen.
  - **BLING** (goud): luxe spullen die in je huis verschijnen: een gouden beeld, een aquarium, een arcadekast, een neonbord en discolampen.
  - **BLOCK SPRAY** (blauw, een drive-in aan de oostrand): rijd erin met een voertuig.
    - Overspuiten kost $400 per ster, daarna ben je de politie kwijt.
    - Repareren en wassen kost $150.
    - Een nieuwe kleur kost $300.
- **Rennen en uithoudingsvermogen:**
  - Houd **RUN** ingedrukt (op Windows/Linux: Shift) om te rennen. Normaal lopen gaat 15 km/h, rennen 27 km/h.
  - Rennen kost uithoudingsvermogen: de gele balk onder je gezondheid. Is die leeg, dan ben je buiten adem en kun je pas weer rennen als hij terug op 30% staat.
- **Eigen huis** (paars huisje op de kaart, aan de oostrand van de stad):
  - **Binnen:** loop naar de voordeur (paarse ring) om naar binnen te gaan. Binnen staan een bed, een bank met tv en een bureau met laptop.
    - In het bed herstel je je gezondheid en je uithoudingsvermogen.
    - Op de laptop koop je upgrades.
    - De gele deur naast de tv gaat naar de garage.
  - **Groter maken:** van SMALL HOUSE naar FAMILY HOUSE ($25.000, met keuken en veranda) en daarna naar VILLA ($75.000, met glazen gevel, balkon, eettafel en boekenkast).
  - **Ondergrondse garage:** rijd de oprit in (paarse ring bij de garage-ingang).
    - De garage begint met 1 plek en groeit tot 4 plekken ($10.000, $20.000, $35.000).
    - Je gekochte auto's en motoren staan hier geparkeerd. Wat niet past, blijft bij GIVEAWAY MOTORS staan.
    - Rijd naar het groene EXIT-bord om weer naar buiten te gaan.
  - Als de politie je zoekt, kun je niet naar binnen.
- **GOLD RESERVE HEIST** (missie 20): de zwaarste klus. Je moet 30 seconden in de kluis blijven, met een alarm van 3 sterren. Daarna rijd je het goud langs twee hoeken van de stad en schud je de politie af bij de garage, binnen 5 minuten. De eerste keer krijg je $15.000, daarna $10.000 per keer.
- **THE ULTIMATE HEIST** (missie 21): de allermoeilijkste klus, binnen 7 minuten.
  1. Eerst beroof je de kassa van de fietsenwinkel (2 sterren).
  2. Dan moet je 45 seconden de kluis van de bank openboren (3 sterren).
  3. Daarna race je met een auto langs alle vier de hoeken van de stad.
  4. Tot slot schud je alle politie af en verstop je de buit bij de garage.

  De eerste keer krijg je $30.000, daarna $25.000 per keer.
- **THE IMPOSSIBLE JOB** (missie 22): de allerzwaarste klus, alleen voor legendes. Je hebt 9 minuten.
  1. Beroof de kassa van de fietsenwinkel (10 seconden).
  2. Boor 60 seconden de bankkluis open, terwijl je 3 sterren hebt.
  3. Race met een auto langs 6 punten door de hele stad.
  4. Ga terug de bank in voor de goudstaven (nog eens 30 seconden, opnieuw alarm).
  5. Schud alle politie af en verstop je bij de garage.

  De eerste keer krijg je $100.000, daarna $80.000 per keer.
- **ONLINE (multiplayer, peer-to-peer, max. 4 spelers)** – iPad en Windows kunnen samen spelen, er is geen server nodig.
  - **HOST A GAME** (hoofdmenu → ONLINE) start de stad als host. Wil je samen in REAL NL spelen, kies dan in het pauzemenu **HOST ONLINE**: iedereen komt dan op dezelfde postcode.
  - **Zelfde wifi:** het spel van de host verschijnt vanzelf in de lijst; tik erop om mee te doen.
  - **Via internet:** de host ziet in het pauzemenu een **uitnodigingscode** (XXXXX-XXXXX). De ander typt die code in en tikt op JOIN. De app opent zelf poort 27016 (UDP) via UPnP op de router. Lukt dat niet, zet die poort dan handmatig door naar het apparaat van de host.
  - Je ziet de anderen met hun naam en gezondheid boven het hoofd, lopend, op de fiets of in hun (getunede) auto. Schieten op elkaar werkt ook (PvP). Verkeer, voetgangers en politie zijn per speler apart.
  - **LEAVE ONLINE** in het pauzemenu stopt het samenspelen. Windows-test met twee vensters: `--mptest-host` en `--mptest-join` (elk met `--appdata <map>`).
- **Geld** verdien je met missies en met 18 stapels geld op de stoep, die na 2 minuten terugkomen. Je geld en je voortgang worden bewaard.
- **Minimap** linksboven. Die draait mee met de camera en toont missiepunten en fietsen.
- **Besturing:** een linker joystick om te bewegen of te sturen, een rechter joystick voor de camera, en de knoppen JUMP, RIDE/DRIVE/EXIT, GAS en BRAKE.
- **Instellingen:** Music aan/uit, Sound effects aan/uit, Auto aim aan/uit, Graphics (laag, midden of hoog: zichtafstand 95, 135 of 180 m, 6, 10 of 14 voetgangers, 4, 7 of 10 auto's), tijd van de dag (schemer, nacht of dag), camerasnelheid, camera-Y omkeren, FPS tonen en voortgang wissen.

## Prestaties: zo is het gebouwd
Het spel draait op vaste 30 FPS. De wereld heeft geen texturen, alleen kleuren per vertex met vast ("gebakken") licht en zelf-lichtgevende ramen. Er zijn alleen blob-schaduwen en geen nabewerking. De stad zit in 64 statische VBO's met frustum- en afstandsculling en mist. Voetgangers en auto's worden hergebruikt (object pooling). De physics zijn simpel (cirkels tegen boxen).
In de Linux-test tekent een frame **ongeveer 50-90 draw calls en 11-26 duizend driehoeken**, afhankelijk van de grafische instelling. De FPS-cijfers uit de Linux-test zeggen **niets** over de iPad: daar is de tijd gesimuleerd.

## Getest
**Op de echte iPad 2, versie 1, automatische test (18-11-2026, 10:43):**

| Onderdeel | Gemiddeld | Systeemlog, 10 s-vensters zonder screenshot |
|---|---|---|
| Lopen | 27,5 fps* | 30,0 fps, traagste frame 29,7 fps |
| Fiets | 29,2 fps* | 30,0 / 29,7 |
| Auto | 29,2 fps* | 30,0 / 29,8 |
| Missie (Welcome Ride gehaald, +$100) | 28,6 fps* | - |
| Kwaliteit laag / midden / hoog | 29,1 / 29,0 / 28,9 fps* | hoog: 30,0 / 29,9 (23 duizend driehoeken, 81 draw calls) |
| Nacht (hoog) | 28,9 fps* | - |

\* Bij het gemiddelde telt het frame mee waarin de test een PNG-screenshot opsloeg. Dat ene frame duurde ongeveer 200 ms. Vanaf versie 2 telt de test die frames niet meer mee. De systeemlog, waarin geen screenshots vallen, laat steeds 30 FPS zien.
Verder: laden 0,3 s, geheugen ongeveer 21-31 MB, geen crash. In-, uitstappen en springen werkten. (De testbeelden van het apparaat zelf staan bewust niet in deze publieke repo.)
Wat er na de iPad-test is aangepast: muren aan de schaduwkant waren bijna zwart, dus er is meer omgevingslicht. **De touch-besturing met je vingers is nog niet door een mens getest.**

**Linux-CI (Mesa, geen iPad), versie 2:** alles compileert zonder waarschuwingen en AddressSanitizer vindt niets. De autotest gaf voor REAL NL:
- **Ingebouwd:** Beverwijk, Breestraat: 9 tegels uit het pakket, 1649 gebouwen, klaar in 1,5 s. Na 600 m reizen lagen de nieuwe tegels binnen 0,2 s klaar.
- **Grote kaart:** werkt.
- **Online (1012JS, Amsterdam):** tegels komen van internet en laden onderweg bij.
- **Downloadmodus:** Groningen 9711LM, 25 tegels, 0 mislukt, 162 kB. Daarna offline gespeeld (9 tegels uit opslag, 1607 gebouwen) en weer verwijderd.

Let op: 9 tegels zijn ongeveer **300 tot 480 duizend vertices**, veel meer dan de verzonnen stad. Of de iPad 2 dat op 25 tot 30 FPS haalt, is **nog niet gemeten**. Zo niet, dan moeten de ramen of de laadafstand omlaag.

Verder doorloopt de autotest:
- lopen, fiets en auto, en missie 1 (gehaald)
- 2 sterren: er komen 2 politieauto's
- schade: health gaat van 100 naar 70
- missiekeuze: Grand Tour start met de speler al in een auto

## Testen op de iPad
1. Sluit de iPad aan, ontgrendel hem en open Phœnix.
2. `py -3.12 tools/ipad_test.py install SmallGiveawayBike1.ipa`
3. `py -3.12 tools/ipad_test.py arm`. Dit zet de automatische test klaar.
4. Open **Giveaway Bike** op de iPad en laat hem ongeveer 90 seconden met rust. Hij speelt dan zelf: lopen, springen, fiets, auto, een missie, laag/midden/hoog en nacht. Daarna gaat hij terug naar het menu.
   Wil je ook de log zien, start dan tegelijk `py -3.12 tools/ipad_test.py log 90`.
5. `py -3.12 tools/ipad_test.py fetch`. Dit haalt het rapport (echte FPS per onderdeel, laadtijd, geheugen) en de screenshots op naar `device_results/`. Die map staat in `.gitignore` en komt dus niet in de repo.
6. Speel daarna zelf, om de touch-besturing te testen.

## Opnieuw bouwen
Push naar `main`. GitHub Actions bouwt dan de iOS-app, de Windows-versie en de Linux-test:
- `SmallGiveawayBike1`: de `.ipa` en `.deb`
- `SmallGiveawayBike1-Windows`: de Windows-zip
- `preview`: Linux-screenshots en het rapport

Ophalen gaat met:
```
gh run download -n SmallGiveawayBike1
```
