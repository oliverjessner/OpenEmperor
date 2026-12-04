# Agriculture — Human Retest für Rule42

Alle **30 neuen menschlichen Ergebnisse sind NOT_RUN**. Nur Oliver trägt nach
der tatsächlichen Handlung **PASS / FAIL / BLOCKED / NOT_RUN** mit Beleg ein.
Automatisierte World-/SDL-Prüfungen und native Beobachtungen haben eigene
Ergebnisse in [testing](docs/testing.md); sie füllen keine Human-Zeile aus.
Die Originaltitel und Reihenfolge der gelieferten Liste bleiben unverändert.
Die alten Videos (3 beobachtet,11 teilweise,7 blockiert,9 nicht gezeigt) sind
historische Beobachtungen, keine Ergebnisse dieses Builds.

## Aktueller Einstieg und Build-Bindung

Aktuelle Auswahl: **6 Hemp reconfiguration (42)**, **Rule42 / policy3 / schema58**,
Marker `authored-hemp-reconfiguration-v1`, revision1. **7** bleibt41/57 und
**9** bleibt39/55. Ein geladener älterer Save behält seine Generation.
Die technischen [Prompt11-Ergebnisse](docs/testing.md#agriculture-final-integration-and-human-retest-prompt11)
sind getrennt dokumentiert. Root baut und prüft die aufbewahrte Main-Datei nach
dem Merge dieses Handoffs und bindet sie im externen lokalen Beleg
`.local/agri-human-20261203/run-01/final-main-handoff.json`. Vor dem menschlichen
Start muss dieser Beleg existieren, seine Schutzprüfungen bestehen und genau
die unten genannte Datei identifizieren. Eine alte Datei oder bloße
Versionsanzeige ersetzt das nicht. Der finale Prompt11-Native-Lauf ist bei
diesem Dokumentationsstand noch **NOT_RUN**; der spätere Beleg erfordert keine
weitere Dokumentations-Commitrunde und vergibt keinen Human-PASS.

| Identität des tatsächlich gestarteten Builds | Wert |
| --- | --- |
| Integrierter Main, Branch und tatsächlicher Status | Vollständiger lokaler/Remote-Main und Porcelain im externen Beleg; getrackter Source sauber, vier unveränderte gelieferte untracked Markdown-Dateien getrennt. Diese können BuildInfo `dirty=true` verursachen. |
| Aufbewahrte ausführbare Datei | `/Users/oli/github/OpenEmperor/.local/agri-human-20261203/run-01/native-p11-final-main/OpenEmperor-AgriHuman-p11-native-p11-final-main.app/Contents/MacOS/openemperor` |
| SHA256, Bytes, Modus und mtime | Tatsächlich gemessene Identität im externen Beleg, gleich der ausgewählten `build-final-main-11/openemperor`-Datei. |
| Build-Konfiguration, SDL/Renderer und Source-Bindung | Tatsächliches Release/arm64, `--version`, BuildInfo, Compiler-/CMake-Bindung und technische Source-Gleichheit zum geprüften Stand im externen Beleg; keine erfundene Clean-Anzeige. |
| Daten / Compatibility-Metadaten | Eigener lizenzierter Datenpfad extern/read-only; tatsächliche Map-/Modellbindung und17 offizielle JSON-Metadaten im eigenen Bundle laut Beleg. |
| Technische Ergebnisse / nativer Start und Save | Exakte Alpha-, Provenance-, Core-, Historical- und Artefakt-Receipts sowie nach dem Merge gemessene finale Native-/F5/F9-/Quit-Guards im externen Beleg. Ältere08/09/10-Native-Läufe bleiben historisch. |
| Vertrag / Karte / Schwierigkeit für diesen Retest | Rule42 / policy3 / schema58 · Cities/Chengdu.map · Normal |
| Menschliche Abnahme | NOT_RUN — kein „Agriculture Feature Complete“ vorweggenommen |

Die vollständigen installierten/extrahierten Emperor-Daten bleiben extern und
read-only. Den folgenden festen Pfad erst nach der beschriebenen Verifikation
starten. Die ausführbare Datei direkt verwenden: Der `.app`-Launcher enthält
bereits benutzte QA-Argumente. Für den menschlichen Menüstart ein frisches
privates Verzeichnis anlegen, nicht das QA-`app-root` wiederverwenden:

```sh
cd /Users/oli/github/OpenEmperor
APP="/Users/oli/github/OpenEmperor/.local/agri-human-20261203/run-01/native-p11-final-main/OpenEmperor-AgriHuman-p11-native-p11-final-main.app/Contents/MacOS/openemperor"
EMPEROR_DATA="/absolute/path/to/your/Emperor-data"
mkdir -p "$PWD/.local/agri-human-retest"
SESSION=$(mktemp -d "$PWD/.local/agri-human-retest/session-XXXXXXXX")
"$APP" --data "$EMPEROR_DATA" --app-root "$SESSION"
```

Im normalen Menü **6**, **Normal**, **Cities/Chengdu.map** wählen. Mit **P**
ausdrücklich auf **Empty city** schalten, sichtbare Auswahl prüfen, dann **Enter**.
Erwartet: pausiert, Tick0, Funds12000, keine gekauften Stadtgebäude, Einwohner,
Warenursprünge oder Warenbestände. Kartenszenerie/Wildlife ist keine gekaufte
Stadt. Das tatsächliche F5-Ziel liegt unter
`$SESSION/saves/sandbox-<clock>-<random>.json`; den vollständigen Dateinamen
notieren. F9 lädt dieselbe Datei. Keine andere Session oder alte Datei als
schema58-Beleg verwenden.
Der **Paid four-house starter** ist eine andere, getrennt protokollierte
Kontrolle:19 bezahlte Gebäude und1404 Bauausgaben im bisherigen Chengdu-Layout,
keine Gratisbewohner/-waren. Direktes `--sandbox ... --hemp-reconfiguration`
wählt den bezahlten Starter; es gibt keinen `--empty`-Schalter.
`--app-root` gehört ausschließlich zum Menüweg, nicht zu Sandbox-/Load-CLI.

## Kurze Bedienhilfe und Voraussetzungen

- **T**: aktuelle Start-/Brandführung, echte Arbeitskräfte, Funds und installierter
  Unterhalt. Vier verbundene Häuser, Well/Ancestor, früh zwei besetzte Watches,
  danach Food Farm+Wheat+Market. Einwanderung, Besuche und Staffing tatsächlich
  abwarten. Pausierte Betriebe kosten weiter Unterhalt und bleiben brandgefährdet.
- Vier Werkzeuggruppen und Seiten über **< tools / tools >**; **H** öffnet Help,
  **PageUp/PageDown** blättert dort, **F1** trennt technische Details vom Normalbild.
  Zahlen1–9 sind Bau-/Auswahlkürzel, keine Geschwindigkeitsstufen. **Space** pausiert,
  **.** macht einen echten Step; sichtbare1×/2×/4× steuern die Zeit, **Z** den Kartenzoom.
- **Ctrl-O/N/M/W/K/J** wählt vorhandene Food Farm/Hemp Farm/Mill/Warehouse/Shop/Mine.
  Food Farm **O**, Wheat/Millet **W/L**, Rice/Cabbage/Soy **Shift-R/C/S**; Hemp **N/M**.
  Parent **Cycle / Auto-clear** bzw. **Ctrl-Backspace** beachten; Auswahl und
  gebundener Elternbetrieb müssen im Normalbild zusammenpassen.
- **Shift-P/F** baut Pump/Quay; **R** dreht nur das gerade aktive Uferwerkzeug.
  **Shift-D/X/V** baut/entfernt Graben bzw. zeigt Wasser; **Shift-H** baut Tent.
  **Shift-M/K/J** baut Mill/Shop/Salt Mine. Mill-Grade1–5 über sichtbare Aktionen;
  **Shift-G** ist der bestehende Rezeptwechsel.
- **Shift-B**: ausgewählte Mill, danach gültiges Warehouse/Gateway; **Shift-I**:
  echten Spices-Auftrag bezahlen. **Shift-L / Ctrl-Shift-L** ändern zukünftige
  Food-Routen des gewählten Warehouses/Shops. Eine geladene Fahrt bleibt ihre
  tatsächliche Verpflichtung. Normaler Inspector zeigt Stock, Incoming und Return.
- **Pause work**, **Drain**, bestätigtes **Demolish** sind verschiedene Schritte.
  **Inspect blocker / Watch / target / Inspector** fokussiert reale Objekte und
  gespeicherte Wege, gibt aber keine Ware, Arbeit oder Schutz. Inflight ist kein
  Schutz; nur echte Inspector-Ankunft zählt, natürlicher Brandablauf ist getrennt.

Die Vorführung bleibt Punkt1–30. Aufbau/Warten für einen späteren Punkt ist
als Voraussetzung mit Session, Tick und IDs zu markieren. Keine Fast-Forward-
Injection, bearbeiteten Saves, Gratiswaren oder künstlichen Bewohner verwenden.
Ein beobachteter Stop bekommt seinen realen Personal-/Saison-/Feuer-/Wege-/Platzgrund.

## Sitzungen und endliche Typmatrix

**A** ist die ausdrücklich leere Hauptstadt für Aufbau, Produktionsketten,
Versorgung und gemischten Langlauf. Die restlichen Sitzungen beginnen ebenfalls
regulär leer; sie trennen zerstörerische Kontrollen von der laufenden Hauptstadt.
Die Tabelle verteilt nur Abnahmefälle, sie ist kein bereits bestandener Bauplan.

| Session | Vorbereiteter Umfang für Punkt26 | Maximal geplante Journal-Schließungen |
| --- | --- | --- |
| B — Hemp leer | Field1 entfernen, Field2 neu kaufen/entfernen, Farm1 entfernen, Farm2 neu kaufen/entfernen; unbenutzte Fälle |4; zwei lifetime Farms und zwei lifetime Fields ausgeschöpft |
| C — Hemp Arbeit/Cargo | Field1 verdienen/drainen/setteln/entfernen; Field2 mit altem Receipt neu verdienen/drainen/entfernen; Source stock physisch abgeben, Farm entfernen |3; beide Field-Epochen und tatsächliche Rollen belegen |
| D — Food | Fünf Food-Feldtypen und deren Farm nach wirklicher Abwicklung entfernen; normale Neubauten/Restquoten notieren |6 |
| E — Plantations | Tea/Lacquer/Mulberry-Blatt und jeweils zugehöriger Shed nach Pickup/Rückkehr/Stockabgabe entfernen |6 |
| F — Ufer/Verarbeitung/Lager | Pump, Quay, Tent, Mill, Shop und ein zulässiges Warehouse nach echten Verpflichtungen entfernen |6; Import-Mill vor ihrem gebundenen Gateway entfernen |

In Rule42 sind die genannten Food/Hemp-Blätter und Quellen, Plantation-Blätter
und deren Quellen, Pump, Quay, Tent, Mill, Shop und Warehouse grundsätzlich
unter ihrem tatsächlichen Vertrag entfernbar. Laufende Arbeit, Kinder, Stock,
Cargo/Reservations, Servicebesuche, Feuer und Current/Begun-Claims bleiben echte
Sperren. Eine Import-Mill muss Salt/Spices verbrauchen und Aufträge setteln;
ihr Gateway-Warehouse wartet auf abgeschlossene Aufträge und die geschlossene
Mill. Es ist nicht mit der permanenten Warehouse-Bindung der separaten Rule21
zu verwechseln. **Salt Mine, Houses, Watches, Service-/Wasser-/Religionsquellen
und nicht unterstützte Industrien** sind keine frei entfernbaren Agriculture-
Owner. Alte Road/Ditch-/neutrale Influence-Wege behalten ihre eigenen Regeln.
Die fünf Food-Feldtypen können separat pausiert werden. Hemp- und Plantage-
Blätter pausieren über ihre tatsächliche Farm/ihren Shed; ihr eigener Drain-
Schritt bleibt für die sichere Abwicklung verfügbar.

Acht Journalzeilen,82 lifetime Körper,58 lifetime Bewegungskanäle sowie die
jeweiligen Kaufquoten bleiben endlich. Geschlossene IDs/Kanäle werden nicht
frei, es gibt weder Refund noch Wiederverwendung. Food: bis fünf Farms,
32 lifetime Fields und acht aktive Fields/Farm. Hemp: zwei lifetime Farms und
zwei lifetime Fields insgesamt, ein aktives Field je Farm. Salt: zwei lifetime
Mines mit je16 Portionen; stadtweit acht Spices-Bestellungen à2, Lizenz40 und
Auftrag12 Funds. Diese Reserven vor Grade5 und Abriss einplanen; erschöpfte
Vorräte sind keine unerklärlichen Stops. Bei weiterer nötiger Typ-/Cargo-Kontrolle
neue benannte Session anlegen und die unveränderten Grenzen dokumentieren.

## Die 30 Punkte — Originaltitel und Reihenfolge

| Nr. | Originalpunkt | Voraussetzung / Session | Erwartetes sichtbares Ergebnis | Erforderlicher Beleg | Neues menschliches Ergebnis | Tatsächlicher Beleg / Notiz |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Neue Stadt starten, Straßen und Wohnhäuser bauen. | A · frischer Menüstart | Menü6, Normal, Chengdu und ausdrücklich Empty zeigen; Straße und Häuser regulär kaufen. | Tick0/Funds12000/0 gekaufte Gebäude, Einwohner und Waren; danach Kosten, neue IDs und Straße. | NOT_RUN | ____ |
| 2 | Einwohner ziehen ein und Arbeitskräfte werden zugeteilt. | A · verbundene Häuser, T-Startführung | Echte Einwanderung und zugewiesen/benötigt an mindestens zwei Betrieben zeigen; anfänglich fehlendes Personal bleibt erklärt. | Bewohner/Arbeitskräfte vor und nach mehreren Ticks, Betriebs-IDs, globale Nachfrage. | NOT_RUN | ____ |
| 3 | Farm mit mehreren Feldern bauen. | A · Food Farm O; echte Auswahl | Mehrere Food-Felder im sichtbaren Arbeitsbereich kaufen; explizite Elternfarm, Auto/clear und genaue kostenlose Ablehnung prüfen. | Farm-/Feld-IDs, aktive/lifetime Plätze, Position und Funds/IDs vor/nach gültigem und ungültigem Versuch. | NOT_RUN | ____ |
| 4 | Weizen und Hirse anbauen und ernten. | A · volle Farmbesetzung, gültige Wege und Saison | Wheat und Millet jeweils wirklich bearbeiten, ernten und zur Farm zurückbringen. | Je Sorte Feld/Grower-ID, Saison, Arbeit, Ernte, geladene Rückkehr und einmaliger Quellbestand. | NOT_RUN | ____ |
| 5 | Reis, Kohl und Soja anbauen und ernten. | A · freie Plätze; Rice-Fertilität100 | Rice, Cabbage und Soy getrennt bis zur gebuchten Rückkehr verfolgen; trockener legaler Reis bleibt vom nassen Bonus unterscheidbar. | Je Kultur Elternfarm, Personal/Saison, Fertilität/Wet-State, Harvest/Cargo/Quellzugang mit Ticks. | NOT_RUN | ____ |
| 6 | Feldarbeiter laufen tatsächlich zu den Feldern und mit Ernte zurück. | A · eine tatsächlich laufende Grower-Fahrt | Denselben Arbeiter mit der Maus auswählen und Feldweg, Arbeit sowie beladene Rückkehr verfolgen. | Gleiche Actor-/Lifetime-ID, Position, Ladung und Quellbestand vor/nach einmaliger Ankunft. | NOT_RUN | ____ |
| 7 | Jahreszeiten beeinflussen das Wachstum. | A · vorher/nachher derselben Saison-Grenze | Bei gleicher Besetzung und intaktem Weg echte Saisonöffnung/-schließung und Arbeitsänderung beobachten. | Zeit, nächstes Fenster, tatsächliche Arbeit; Feuer-, Personal- und Wegeblocker ausschließen. | NOT_RUN | ____ |
| 8 | Bewässerung mit Pumpen und Gräben funktioniert. | A · legaler Pumpenstandort; Shift-P/R, Shift-D/V | Pumpe regulär kaufen/besetzen und Gräben bis zum Feld versorgen; Dry/Wet an tatsächlicher Arbeit vergleichen. | Orientierung/Zellrollen, Pumpen-ID, Grabenverbindung, echtes Wet und Wachstum; keine Vorschaufarbe als Versorgung zählen. | NOT_RUN | ____ |
| 9 | Pumpenbrand unterbricht die Bewässerung; danach funktioniert sie wieder. | A oder getrennte Feuerkontrolle · zuvor versorgende Pumpe | An genau dieser Pumpe natürliches Feuer, Versorgungsausfall und spätere wirkliche Wiederbefüllung zeigen. | Pumpen-ID, Versorgung vor Feuer, Feuerbeginn, Ausfall, Ablauf/echte Inspector-Ankunft und spätere Refill-Phase. Ohne Ereignis BLOCKED/NOT_RUN. | NOT_RUN | ____ |
| 10 | Fischerhafen bauen: Boot fährt aus, fängt Fisch und kehrt zurück. | A · legaler Hafen, Personal und Wasserweg; Shift-F/R | Ein identifiziertes Boot bis Fang, geladener Rückkehr und einmaliger Entladung verfolgen. | Quay-/Boat-ID, Ausrichtung, tatsächlicher Fang/Cargo, Dock und Fish-Bestand vor/nach Entladung. | NOT_RUN | ____ |
| 11 | Jagdzelt bauen: Jäger verfolgt Tiere und bringt Fleisch zurück. | A · Jagdzelt Shift-H; Personal und lebende Beute | Einen Jäger bei Verfolgung, echtem Fang und geladener Rückkehr bis zur Entladung beobachten. | Tent-/Hunter-/Prey-ID, Ziel/Position, Meat-Cargo und einmaliger Quellzugang. | NOT_RUN | ____ |
| 12 | Tee, Lack, Maulbeeren und Hanf produzieren. | A · Materials; N/M für Hemp, Ctrl-N zur Auswahl | Tea, Lacquer, Mulberry/Raw Silk und Hemp regulär produzieren; tatsächlichen Pickup/Quellrücklauf und verständlichen Status zeigen. | Vier Quellen/Blätter, Personal/Saison, tatsächliche Rückkehr, gebuchter Goods-/Materialbestand; kein erfundener Tending-Loop. | NOT_RUN | ____ |
| 13 | Seide und Lackwaren herstellen. | A · Mulberry/Silkworm, Weaver, Lacquer/Logging/Maker | Zurückgelieferte Raw Silk zu Silk und Wood+Lacquer zu Lacquerware verarbeiten. | Input-Ankünfte und Debits, Verarbeiter-ID, abgeschlossene Arbeit und tatsächlicher Output getrennt. | NOT_RUN | ____ |
| 14 | Alle sieben Lebensmittel gelangen zum Haushalt und werden konsumiert. | A · EINEN bewohnten Haushalt vorab festlegen | Alle sieben Raw-Food-Typen zu demselben Haus liefern und dort später verbrauchen; sie müssen nicht gleichzeitig lagern. | Raw7-Arbeitsblatt: Ursprung, Zielhaus-ID, angenommene Menge/Ankunftstick und später dessen eigener Verbrauch je Sorte. | NOT_RUN | ____ |
| 15 | Mühle bauen und Mahlzeiten der Stufen 1–4 herstellen. | A · Mill Shift-M, Shop Shift-K, freier Elternmarkt | Rezepte1–4 über sichtbare Grade-Aktionen einstellen und aus realen verschiedenen Zutaten fertigstellen. | Je Grad Input-Debit, echte Arbeit/Completion, gebuchte Mahlzeiten; Rezeptwahl allein genügt nicht. | NOT_RUN | ____ |
| 16 | Salzmine bauen und Salz zur Mühle liefern. | A · Salt Mine Shift-J, laufende Mill; Mine-Quote beachten | Endliches Salt wirklich fördern und physisch an die Mill liefern; Ablehnungsgrund der dritten Mine prüfen. | Mine-ID/Rest16, Arbeit, Salt-Transport, angenommener Mill-Zugang; Quote/Geld/Kanalgrenze getrennt. | NOT_RUN | ____ |
| 17 | Gewürze importieren und physisch zur Mühle transportieren. | A · Mill Ctrl-M, gültiges Boundary-Warehouse und freie Angebote | Gateway für gewählte Mill binden, Auftrag regulär bezahlen und Caravan bis zur wirklichen Mill-Ankunft verfolgen. | Lizenz40, Auftrag12 für2 Spices, citywide Restbudget, leere Ausfahrt → Boundary-Cargo → akzeptierter Mill-Bestand. | NOT_RUN | ____ |
| 18 | Mahlzeiten der Stufe 5 herstellen, liefern und konsumieren. | A · verdiente Raw-Zutaten sowie Salt/Spices | Grade5 committen, herstellen und über die reale Kette bis zum späteren Verbrauch eines konkreten Hauses verfolgen. | Supplement-Ankunft vor Debit, Rezept/Completion, Grad5-Ladung, Hausannahme und dessen späterer Grade5-Verbrauch. | NOT_RUN | ____ |
| 19 | Lagerhaus erhält Nahrung und liefert sie an ein anderes Lagerhaus. | A · zwei Warehouses, verdiente Nahrung; Ctrl-W/Shift-L | Zulässige Relay-Route A→B wählen; physisch angenommene Ware und unveränderte laufende Ladung beim Zukunftsroutenwechsel zeigen. | Beide Warehouse-IDs, Transfer/Ladung, Abfahrt/Ankunft, alte Fahrt versus neue Einstellung; keine automatische Spiegelung. | NOT_RUN | ____ |
| 20 | Lagerhaus liefert Nahrung direkt an Haushalte. | A · Warehouse mit echter Nahrung und berechtigtes Haus | Houses-Route wählen und Warehouse→House-Ladung bis zur angenommenen Lieferung und späterem Verbrauch verfolgen. | Tatsächlicher Warehouse-Owner, Zielhaus, Ware/Grad, Ankunft und eigener Verbrauch; keine Market-Fahrt umbenennen. | NOT_RUN | ____ |
| 21 | FoodShop liefert Mahlzeiten über einen Markt zum Haushalt. | A · gebundener Shop/Markt, fertige Mahlzeiten; Ctrl-K/Shift-L | Mill→Shop→Parent Market→House physisch verfolgen; den direkten Shop→House-Pfad getrennt kontrollieren. | Permanenter Elternmarkt, gleiche Ware/Grad/Mengen je Teilfahrt, konkretes Haus und späterer Verbrauch. | NOT_RUN | ____ |
| 22 | Tee, Seide und Lackwaren werden in höheren Hausstufen tatsächlich verbraucht. | A · tatsächlich berechtigte höhere Häuser und Versorgung | Tea, Silk und Lacquerware real anliefern und jeweils vom tatsächlich benötigenden Haus verbrauchen lassen. | Aktuelle Hausstufe/Bedarf, Quelle, Lieferung und eigener Verbrauch: z.B. Tea Common10, Silk Elite14, Lacquerware Elite15; Grafik allein genügt nicht. | NOT_RUN | ____ |
| 23 | Gebäude und Felder pausieren: Produktion stoppt korrekt. | A; destructive Schritte in B–F getrennt vorbereiten | Betrieb und Food-Feld separat pausieren; Hemp-/Plantage-Blätter über die tatsächliche Farm/den Shed pausieren, eigener Blatt-Drain bleibt verfügbar. Neue Arbeit stoppt, zulässige laufende Rückkehr darf enden; danach fortsetzen. | Owner/Field, Pausezeit, Arbeit/Cargo/Bestand vorher/nachher; Pause ist weder Drain noch kostenlose Stilllegung. | NOT_RUN | ____ |
| 24 | Straße unterbrechen und reparieren: Transporte laufen wieder. | A · identifizierter beladener Transport | Freies zukünftiges benötigtes Straßensegment entfernen, erhaltene Ladung beobachten, reparieren und dieselbe Fahrt abschließen. | Transfer, Road-Zelle, Blocker/Cargo/Reservierung; belegte oder begonnene Kante muss atomar und kostenlos verweigert werden. | NOT_RUN | ____ |
| 25 | Volle Lager verhindern weitere Einlagerung ohne Warenverlust. | A oder frische Kapazitätskontrolle · echter voller Empfänger | Reale Kapazität samt Incoming/Return-Reservierung erreichen; Waren bleiben erhalten und nach normalem Freimachen abwickelbar. | Bestand+Cargo+Reservations vor/voll/nach Freigabe, vollständige Mengenbilanz; kein Save-Edit. | NOT_RUN | ____ |
| 26 | Betriebe und Felder sicher abreißen und neu bauen. | B–F · frische dokumentierte Sitzungen und Typmatrix unten | Je unterstützter Kategorie leeren und wirklichen Work/Cargo-Fall Drain→Settlement→Demolish→Neukauf zeigen, besonders Hemp. | Neue IDs, echte Kosten, geschlossene Historie, Nullrefund; genaue Rolle bei Blockade und geschützte Typen/Restquoten ausdrücklich zeigen. | NOT_RUN | ____ |
| 27 | Gebäude, Arbeiter, Boote und Tiere mit der Maus auswählen. | A/B–F · normale Auswahl, keine Tastatur-Ersatzwertung | Gebäude, Grower, beladenen Kurier, Boot, Jäger und Tier sichtbar mit der Maus anklicken; Überlappung und transparente Ränder prüfen. | Zeiger+Klick+passender Inspector/ID bei1×/2×/4×. Externe CUA-Mausautomation ist NOT_VERIFIED, nicht Human-PASS. | NOT_RUN | ____ |
| 28 | Grafik, Animationen, Zoom und Kamerabewegung funktionieren. | A · aktuelle Art/Bewegung und normales Fenster | Mill, Salt Mine, Tent, Shop und tatsächliche Actor-/Cargo-Phasen bei Zoom/Pan/Resize/Fokuswechsel prüfen. | Lesbare Bilder und Bewegungssequenz, echte Tiefe/Überdeckung, UI-Lesbarkeit; eigene Art ist keine Original-Parität. | NOT_RUN | ____ |
| 29 | Während eines beladenen Transports speichern und laden (F5/F9). | A und benannte Cargo-Kontrollen · echter geladener Zustand | Pausiert F5 speichern, sichtbar weiterlaufen/Step, F9 laden und einmalige korrekte Weiterankunft beobachten. | Voller gespeicherter Tick, Quelle/Ziel/Actor/Lifetime, Position, Phase, Cargo, Reservierung und eigener F5-Pfad; Recovery gesondert. | NOT_RUN | ____ |
| 30 | Stadt längere Zeit laufen lassen: keine Abstürze, verschwundenen Waren oder unerklärlichen Produktionsstopps. | A · gemeinsame gemessene Reife vorher deklarieren | Mindestens20400 zusätzliche normale Ticks der gemischten Stadt beobachten; Fehler und endliche Supplements vollständig protokollieren. | Start/Reife/Ende und Zwischenstände je Haus: Ankünfte/Verbrauch/Mängel/Abwanderung/Stufe; Personal/Feuer/Funds/Steuer/Unterhalt/Bestand+Cargo getrennt. | NOT_RUN | ____ |

## Kurze Belegblätter

Pro Eintrag Session, Video/Zeitstelle sowie Quelle, Ziel und tatsächlich
relevante IDs nennen. **Ankunft und späterer Verbrauch sind zwei Belege.**
Alle Mess-/Ergebnisfelder sind bis zur wirklichen Beobachtung leer.

### Raw7 — Punkt14, derselbe gewählte Haushalt

Gewählte bewohnte House-ID: ____ · Session: ____ · Aufnahme: ____

| Sorte | Quelle / Transfer | Angenommen: Tick / Menge | Später eigener Hausverbrauch: Tick / Zähler vorher→nachher | Beleg |
| --- | --- | --- | --- | --- |
| Wheat | ____ | ____ | ____ | ____ |
| Millet | ____ | ____ | ____ | ____ |
| Rice | ____ | ____ | ____ | ____ |
| Cabbage | ____ | ____ | ____ | ____ |
| Bean Curd aus Soy | ____ | ____ | ____ | ____ |
| Fish | ____ | ____ | ____ | ____ |
| Meat | ____ | ____ | ____ | ____ |

### Mahlzeiten — Punkte15/18/21

| Grade | Zutaten-/Supplement-Ankünfte und echter Debit | Arbeit / fertig: Tick | Mill→Shop→(Markt oder direkt)→konkretes Haus, angenommene Menge/Tick | Später dessen eigener Grade-Verbrauch / Beleg |
| --- | --- | --- | --- | --- |
| Grade1 | ____ | ____ | ____ | ____ |
| Grade2 | ____ | ____ | ____ | ____ |
| Grade3 | ____ | ____ | ____ | ____ |
| Grade4 | ____ | ____ | ____ | ____ |
| Grade5 | ____ Salt/Spices vor Debit | ____ | ____ | ____ |

Jede Zeile benötigt einen konkreten Empfänger und seinen späteren Verbrauch;
es ist kein zusätzlicher Vertrag, dass alle fünf Grade dasselbe Haus beliefern
müssen. Den Shop→ParentMarket→House-Pfad und weiterhin direkten Shop→House-Pfad
mit ihrer tatsächlichen Route unterscheiden. Rezeptauswahl oder Stadtgesamt-
verbrauch ersetzt keinen dieser Belege.

### Luxus — Punkt22

| Ware | Tatsächlich benötigendes Haus / aktuelle Stufe | Reale Lieferung: Quelle, Menge, Tick | Eigener Verbrauch vorher→nachher / Tick / Beleg |
| --- | --- | --- | --- |
| Tea | ____ (z.B. Common10) | ____ | ____ |
| Silk | ____ (z.B. Elite14) | ____ | ____ |
| Lacquerware | ____ (z.B. Elite15) | ____ | ____ |

Reale natürliche Entwicklung und aktuelle Hausbedürfnisse zählen; kein pauschales
Elite17- oder ununterbrochenes Top-Level-Ziel hinzufügen.

### Geladenes F5/F9 und Recovery — Punkt29

```text
Session / Aufnahme / Zeitstelle:
Build / Rule42 / policy3 / schema58:
Quelle / tatsächliches Ziel / Actor- und Lifetime-ID:
Tick / Position / Phase / Cargo / Reservierung vor F5:
Eigener manueller F5-Pfad / SHA falls gemessen:
Nach F5 tatsächlich weiter bis Tick:
Nach F9 gespeicherter Tick / Position / Phase / Cargo / Ziel gleich?:
Einmalige spätere Ankunft / Stock vorher→nachher / Tick:
Recovery: ausgewählter echter Eintrag, eigenes Ziel und tatsächliche Fortsetzung:
Menschliches Ergebnis: NOT_RUN
```

Pausieren, wenn die normale F5/F9-Schaltfläche dies verlangt; eine dann bewusst
gesperrte Running-Aktion nicht ungeprüft als Fehler melden. Für jede betroffene
Food-/Goods-/Grower-/Boat-/Hunter-/Salt-/Spices-Situation einen wirklich verdienten
Zustand verwenden. Ein technischer zweiter Prozess und Recovery-Ergebnisse
bleiben neben dem menschlichen Eintrag getrennt dokumentiert.

Ein vorverdienter Regression-Save ersetzt den leeren Start nicht. Nur eine
explizit benannte eigene Checkpoint-Datei verwenden, in ein neues Verzeichnis
kopieren und das Original unverändert lassen. Dieser vorhandene Ladeweg wählt
58 automatisch; weder `--hemp-reconfiguration` noch `--app-root` hinzufügen:

```sh
EARNED_SAVE="/absolute/path/to/earned-rule42-schema58.save.json"
COPY_DIR=$(mktemp -d "$PWD/.local/agri-human-retest/loaded-XXXXXXXX")
cp -p "$EARNED_SAVE" "$COPY_DIR/manual.save.json"
"$APP" --data "$EMPEROR_DATA" --load-sandbox "$COPY_DIR/manual.save.json"
```

F5 schreibt hier auf `manual.save.json` in der Kopie. Nur ein tatsächlich
schema58-gebundener Checkpoint prüft42; eine41-Datei wird beim Laden nicht zu42.

### Gemischter Langlauf — Punkt30

Gemeinsame Reife vorab definieren und tatsächlich beobachten: die geplanten
Pflanzen-/Food-/Materialketten haben echte Arbeit/Rückläufe und die relevanten
Ankünfte/Verbräuche erreicht. Bloßes Bauen oder eine beliebige alte Seed-Zeit
ist keine gemeinsame Reife. Punkt14 sowie alle Grade/Luxusfälle bleiben ihre
eigenen Belege; sie werden nicht aus einem positiven Endbetrag abgeleitet.

Session: ____ · Reifekriterien: ____ · tatsächlicher Reifetick: ____
Endtick mindestens Reifetick+20400: ____

| Messung | Reife | Zwischenstand / Tick | Ende / Tick |
| --- | --- | --- | --- |
| Bewohnte House-IDs; eigene Ankünfte/Verbräuche je Typ | ____ | ____ | ____ |
| Fehlbedarf, Bewohner/Abwanderung, Hausstufe/Devolution je Haus | ____ | ____ | ____ |
| Zugewiesene/benötigte/gesamte Arbeitskräfte | ____ | ____ | ____ |
| Feuer, tatsächliche Schutzankünfte, natürliche Abläufe | ____ | ____ | ____ |
| Gehaltene Ware / Cargo / Reservierungen; endliches Salt/Spices | ____ | ____ | ____ |
| Funds | ____ | ____ | ____ |
| Kumulative Bauausgaben | ____ | ____ | ____ |
| Kumulative tatsächliche Steuern | ____ | ____ | ____ |
| Kumulativer installierter Unterhalt | ____ | ____ | ____ |
| Sonstige reguläre Zahlungen, z.B. Spices | ____ | ____ | ____ |

Betriebsbilanz im Fenster = tatsächliche Steuerzunahme minus Unterhaltszunahme;
Bauausgaben und sonstige Zahlungen zusätzlich getrennt abgleichen. Ein positiver
Funds-Endstand aus dem Startpolster beweist keine positive laufende Bilanz.
Schulden, Verluste, Crash oder unerklärte Stops mit genauer Ursache festhalten;
ein endlicher Erfolg beweist keine universelle Fairness.

## 17 Befunde → Korrektur und Nachtest

| ID | Aktuelle Korrektur / offene Grenze | Nachtest |
| --- | --- | --- |
| F01 | Sichtbare Rule42/Empty-/Paid-Auswahl; Start und echte Baukosten getrennt |1,29|
| F02 | Vier Toolgruppen, Seiten, feste Spielkontrollen und lesbares Help |3,12–21,27–28|
| F03 | Normaler Status/Stock/Blocker zuerst; technische Details in F1; echte Feldlinks |2–7,12,23,26|
| F04 | Tatsächliche Betriebs-/globale Besetzung und nächster Handlungsschritt |2,4–8,12,23|
| F05 | Saison, nächstes Fenster und verbleibende Simulationsticks statt falscher Sofortarbeit |4–7,12|
| F06 | Gemeinsame Geometrie, expliziter Parent/Auto-clear und unverwechselbare Elternwahl |3,5|
| F07 | Food8 aktiv/Farm, globale Lifetime- und Körper-/Kanalgrenzen; Hemp hat eigene Limits |3,26|
| F08 | Pump-Zellrollen, Orientierung und genaue World-Verweigerung; echte Versorgung separat |8–9,24,29|
| F09 | Quay-/Dock-/Wasserprüfung aus gemeinsamer Autorität; echte Bootsfahrt |10,24,27–29|
| F10 | Salt-Mine-Quote2, endlicher Deposit16, Funds/Körper/Kanäle getrennt erklärt |16–18|
| F11 | Acht geometrische Shop-Ursprünge am echten1×1-Markt; tatsächliche Parent-Bindung |15,18,21|
| F12 | Eigene erkennbare Tent-/Mine-/Mill-/Shop-Geometrie; keine neue Original-Art-Qualifikation |11,15–16,21,27–28|
| F13 | Tatsächliche Rolle, Lifetime, Phase und Ladung inkl. Salt/Spices; Originalanimationen weiter begrenzt |6,10–11,17,27–29|
| F14 | Rule42-Hemp-Drain, lokale Field-Epochen, echte Rückkehr/Stockabgabe und Neukauf |12,23,26,29–30|
| F15 | Permanente Typunterstützung zuerst; leere Inspector-Hin-/Rückreise als echte Servicepflicht |23,26,29|
| F16 | Hemp4/Pottery/leer/gemischte Ladung korrekt benannt; keine Änderung der tatsächlichen Ware |12,19–20,27|
| F17 | T-Startführung, Warnung vor Risiko, echte Protection versus Inflight-ETA und gespeicherter Weg |1–2,8–9,23,30|

## Ergebnisregeln und Übergabe

Für jeden Punkt die vollständige Handlung samt Beleg ausführen: **PASS**;
ein reproduzierter Widerspruch ist **FAIL**; eine konkrete fehlende Voraussetzung
ist **BLOCKED**; nicht ausgeführt ist **NOT_RUN**. Fehlende Aufnahme ist kein
automatisches FAIL. Ansage: „PunktN: Ich mache … Erwartet ist … Tatsächlich sehe
ich …“; relevante Ansicht einige Sekunden lesbar stehen lassen. Bei Problemen
Position/Orientierung, Werkzeug, Parent, konkrete Meldung und unveränderte
Budgets/IDs erfassen; private Saves/Logs benennen statt Inhalte zu verändern.

Die externe CUA-Mausbrücke ist **NOT_VERIFIED**; keine Koordinaten-Offsets oder
Tastaturwahl als Maus-PASS ausgeben. Technische native Resize-Beobachtungen
betreffen08 und10, nicht09; sie schließen keinen menschlichen Punkt. Native
Automation, technische Nachweise und dieser unassistierte Human-Lauf bleiben
getrennt. Ein allgemeiner Stadtbrand ersetzt insbesondere keinen Pumpenbrand.
Wenn die tatsächlich versorgende Pumpe nicht rechtzeitig natürlich brennt,
bleibt dieser menschliche Unterfall BLOCKED/NOT_RUN; kein erzwungenes Feuer als
unassistierten Ablauf ausgeben.

Noch offene FAIL/BLOCKED/NOT_RUN-Zeilen mit Videozeit, tatsächlichem Zustand und
Folgeauftrag sammeln. Erst echte menschliche Beobachtung füllt das Ergebnisfeld;
kein automatischer Gesamtbericht und kein Formular gewährt vorab „Agriculture
Feature Complete“ oder Original-Parität.

## Historische Checklisten und technische Identitäten

Die folgenden früheren Rule41/38-Anleitungen und Ergebnisse sind ausschließlich
historisch. Ihre953-Datei-Freeze, älteren Binärdateien und gespeicherten Zustände
identifizieren **nicht** den aktuellen Rule42-Retest. Ihre Human-Ergebnisse
bleiben ebenfalls NOT_RUN. Für den neuen Lauf gilt nur der aktuelle Block oben.

### Historische Agriculture-Human-Checklisten

All human checks below are **NOT_RUN**. Mark each **PASS / FAIL / NOT_RUN**
only after you perform it. Automated World tests, scripted SDL and native Metal
captures have separate results in the [technical acceptance](docs/testing.md).

## Advanced Food logistics — Rule41 / policy3 / schema57

Choose regular **7 Food logistics (41)** and verify **Rule41 / policy3 / schema57**,
marker `authored-advanced-food-logistics-v1`, revision1. This inherits Rule40,
including paid Salt/Spices and grade5 recipes. Older saves retain their exact
generation. The Rule38 and Rule39 instructions below are historical checks for
those separate modes.

### Reproducible current-build start

The recorded videos' analysis commit is
`45b38e65a334967a9364c4665dd74731fd1c20e4`; that does not identify their executable.
For the next run, build and launch the current checkout explicitly. From the
repository root, use your own read-only data directory and a fresh session:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build --parallel
mkdir -p .local/agri-human-start
git rev-parse HEAD
git status --porcelain --untracked-files=no
./build/openemperor --version
shasum -a 256 ./build/openemperor
mkdir .local/agri-human-start/run-01 &&
./build/openemperor --data "$PWD/.local/gog-extracted/app" \
  --app-root "$PWD/.local/agri-human-start/run-01"
```

Choose another suffix if `run-01` exists; preserve earlier evidence. Keep the
Git/dirty/version/hash output and Release configuration with this run's notes.
The executable's embedded build revision may precede the latest commit; record
both rather than treating a display version or analysis commit as its identity.
Keep the build's adjacent `resources/Compatibility` metadata, which contains no
Original assets. A missing data directory must be corrected before starting.

Select **7 Food logistics (41)**, **Normal** and **Cities/Chengdu.map**. Press
**P** until the displayed selection is **Empty city**, then confirm the visible
map, Rule41/policy3/schema57, difficulty and start type before **Enter**.
Empty must start paused at tick0 with no paid city buildings, inhabitants or
goods and12000 Funds. Original scenery/wildlife is not paid city construction.
Record the native start view and the actual F5 save separately; check its
generation, map, tick, construction, inhabitants and inventories. These checks
are **NOT_RUN** until performed for this build.

To test the other start type, create a separate fresh session, select **Paid
four-house starter** and verify real purchases/budget debits. On the supplied
Chengdu layout the historical starter spends1404 and retains10596 at tick0;
its buildings do not make an empty city. There are no free residents or goods.
The unchanged fresh direct `--sandbox Cities/Chengdu.map
--advanced-food-logistics` path selects the paid starter, not Empty city.
There is no `--empty` flag; `--app-root` works only with the normal menu and
must not be combined with a direct sandbox/load mode.

### Retained Rule41 technical evidence

The full cold candidate matrix passes **529/529** in each of Debug, Release and
ASan/UBSan with zero skips, alongside **46/46** focused checks. Independent
core74×3 and historical comparisons pass. Scoped Cocoa/Metal startup, genuine
loaded-cargo full-byte F5/F9 and1×/2×/4× observations pass. These automated
results complete no human check. Native mouse automation and distribution
acceptance remain **NOT_RUN**.

Validated Release: `.local/agri-mac17/alpha01-release/openemperor`, SHA256
`1e46f3034807d859491d536634621f00da908154c639d669cf614ab71f0c6b67`.
The953-file source freeze is
`8ffe5a6e134b09b33ed9523bf2dbe6cdf4cea3cede796201ba09550bbf0cc269`.
Actual paid seeds are under
`.local/agri-mac17/ctest-paid-city-962d528f4fe8414e906acf6960f477ba/creator/`;
native writable copies/captures are isolated in
`.local/agri-mac17/native-01/session-01/`. Record your actual checkout and the
[complete technical scope](docs/testing.md#advanced-food-logistics-agri-mac17)
before a human run. This binary records base6e91f704 plus the frozen source;
publication does not claim a later rebuild. Do not substitute an older mode.
The paid mixed city ends with−6270 Funds and proves no economic stability.

For a loaded check, copy an explicitly retained, earned Rule41
checkpoint into a new writable directory and use `--load-sandbox` on that copy.
F5 writes to the copy. Preserve the source checkpoint, its independent replay
and Recovery evidence. Never manufacture funds, stock, inhabitants or arrivals
by editing a save.

**Ctrl-W** selects paid Warehouses; **Ctrl-K** selects Food Shops. With one
selected, **Shift-L** changes its route; **Ctrl-Shift-L** cycles Warehouse routes
backwards. Warehouses cycle **Automatic → Markets → Houses → Relay → Automatic**;
Relay names the other paid Warehouse. A Food Shop toggles **Direct House /
Parent Market**. The toolbar and Help expose the same controls. The immutable
Shop/Market binding remains the parent identity; choosing Parent Market still
requires real meal movement and accepted Market arrival.

| Human check | Actions and expected evidence | Result |
| --- | --- | --- |
| Explicit mode and ordinary paid setup | Verify 41/3/57 before construction or loading. Build through normal controls and allow actual immigration, staffing and production. Refused placements spend nothing and allocate no identities. | NOT_RUN |
| Acyclic Warehouse relay | Select Warehouse1, choose Relay to Warehouse2 and follow the actual loaded courier, arrival and later delivery. Attempt the opposite relay while the first binding would form a cycle: retain the precise refusal and unchanged route, funds, stocks and IDs. Switch through Markets/Houses/Automatic and verify the selected owner and route label. | NOT_RUN |
| Warehouse direct House delivery | Choose Houses and observe a physical raw or meal trip to an eligible occupied House. Record accepted arrival and later actual consumption separately from dispatch and stock. A shortage or full recipient must expose its actual blocker. | NOT_RUN |
| Shop → Market → House meals | Select the Shop with Ctrl-K, choose Parent Market and observe its actual loaded trip to the bound Market. Follow each earned meal grade through Market stock, physical Market→House arrival and House consumption, including genuine Salt/Spices grade5. Toggle Direct House and observe the inherited direct path in the same generation. | NOT_RUN |
| Sole mixed inventory and limits | Inspect all seven raw and five meal columns, actual incoming cargo and reserved return room. Warehouse Food shares capacity32/per-kind4. Houses share capacity8, with raw Food capped at4 including incoming claims; meals use that same House account. Route changes create no mirror inventory, stock, receipt, need timer or capacity. | NOT_RUN |
| In-flight policy change and blockers | Save during a real loaded trip, then change the future route. The already dispatched trip retains its destination, cargo, route witness and safe begun edge. Observe staff, operation, fire, cut-road and full-storage blockers through ordinary play; restore eligibility and verify continuation without discarding or duplicating cargo. | NOT_RUN |
| Actual grade5 inspection | Verify positive earned grade5 output and the House's actual grade5 first receipt/consumption only after those events occur. Check its current FoodQuality requirement against the held/consumed portions; a dispatch or inspector must grant nothing. | NOT_RUN |
| F5/F9 and Recovery | At loaded Warehouse relay and loaded grade5 Market→House movement, pause and record tick, IDs, target, cargo, reservations, edge progress and all12 stock columns. F5, one real paused step and F9 must restore the saved values; continue without a duplicate arrival. Reopen a genuine listed Recovery checkpoint into a separate manual target. | NOT_RUN |
| Zoom, picking and layout | At 1×/2×/4× use Z or the wheel, inspect both Warehouses, Shop, Market, House and actual loaded courier. Check small/large windows, Help, panel scrolling, focus loss and cancellation. Record physical display density and actual pointer selection separately from keyboard selection. | NOT_RUN |
| Bounded mixed-city continuation | Follow actual arrivals and consumption for every occupied paid House for20400 ticks after observed maturity, with mixed raw/meals and the other real production chains. Record missed demands, shortages, staff, fires, Funds and upkeep. A bounded success does not establish universal fairness or economic stability. | NOT_RUN |

The inherited lifetime82-body/58-channel bounds and eight-row retirement journal
remain. No refund, automatic migration, replacement Food ledger or inspector
authority is admitted. The current lineage has nine supported plant kinds;
Fish and Meat make eleven production origins. Do not infer two additional
plants from that count. All Rule41 human observations above remain **NOT_RUN**
until a person performs and records them.

## Historical Rule38 validation

The retained Rule38 automated matrix passes 451/451 tests in each of Debug, Release and
ASan/UBSan, independent 74-case core comparisons and historical persistence.
The real paid Rule38 city passes all 14 whole-city gates through 120000 ticks,
including ten complete post-maturity years. Native Metal/Cocoa keyboard and
full-byte F5/F9 checks pass. The resource-complete native probe also passes
with qualified Original graphics at 1×/2×/4× and unchanged input guards.
That Rule38 automated mouse selection remains **NOT_VERIFIED** after the desktop
tool returned `noWindowsAvailable`. These results do not complete any human row.
House retention uses actual source-row needs; uninterrupted Elite17 is not required.

## Build and isolated session

Implementation commit: **ac10fc5782ff77a559319f4df078373cc8912949**. Record your checkout
with `git rev-parse HEAD`. The validated Release executable is
`.local/agri-mac14-close/close05-release/openemperor`, SHA256
`d0e4917afccc1456fb174a3582539d8c2045f116b48a5a6d0e78bc362c407c74`.
Its displayed build revision is merged baseline
`aa58837df2dae184669cb9b096045d7b98f93923` plus the reviewed source changes.
The exact 931-file source freeze is
`78735142a4b8e290188e5715c92f1c971f1566e1ed26a5fb100313ffcab4a4fb`;
see the [technical acceptance](docs/testing.md#final-agriculture-integration-agri-mac14).
Keep the build's adjacent `resources/Compatibility` directory: it contains
public metadata needed to admit your own Original graphics. It contains no
Original assets. This is a locally validated build, not an installed release.
Target: native macOS **arm64**, SDL3/Metal, **Rule38 / policy3 / schema54**,
marker `authored-quality-aware-food-dispatch-v1`, revision1, with the inherited
irrigated-harvest marker/revision. Loading an older save retains
its older rules; it does not test Rule38.

From the repository root, launch the validated Release executable with your
own read-only Emperor data and a fresh private session directory:

```sh
.local/agri-mac14-close/close05-release/openemperor \
  --data "$PWD/.local/gog-extracted/app" \
  --app-root "$PWD/.local/agri-mac14/human-menu-final-05"
```

Use a fresh session path. Select **8 Quality-aware Food (38)**, **Normal**,
**Cities/Chengdu.map**, then **Start sandbox**. **Up/Down** changes the selected
map; **P** switches between the paid starter and **Empty city**, and **Enter**
starts. The paid four-House Chengdu starter spends1404 Funds at tick0, with
no residents or stock; Empty city is suitable for manual paid construction.
The ordinary starter is a separate bounded layout, not the all-chain QA plan.
Current Rule38 empty-source checks also cover **Cities/Xia.map** and
**Cities/Loulan.map** with exact schema54 restores and64 continuation ticks.
The separate actual starter attempt refuses Xia because a road overlaps live
wildlife/a Hunter claim, and Loulan because no legal empty24×13 area exists. Retain the exact refusal and
choose **Empty city** explicitly for ordinary manual paid construction.
Historical Xia starter/luxury success does not establish a current starter;
a starter refusal does not mean the whole map is unsupported.

Use ordinary paid construction, immigration and production. Do not edit funds,
residents, inventory, House level or source models.

For a shorter all-chain check, the actual Release-paid city is retained privately
at `.local/agri-mac14/paid-complete-city-pcdvojm4/creator/seed.save.json`, tick20000,
SHA256 `9524df8b085ff81f82d5410a61b7dc7e52911fd45bb0ad13daee7d7ecee7de18`.
The same directory's `whole-city-final.save.json` is the earned tick120000 result,
SHA256 `814ff3d5cc0a3060e8c4ecabbef3ad52641e74a31ebe64f8d8ce9f6c7289e491`.
For loaded-Grower F5/F9, use
`.local/agri-mac14/irrigated-checkpoint-events-krufuxkw/visual-creator/food-grower-loaded.save.json`,
tick1715, SHA256 `0971dcfa75fae3a54cb077e8c3b2c92ab71e048bced130b6e217e078ab4f8cd3`.
These are earned private checkpoints, not files distributed in Git.

Copy a checkpoint to a fresh writable target before direct loading:

```sh
OE_PLAYTEST_ROOT="$PWD/.local/agri-mac14/human-loaded-final-05"
mkdir "$OE_PLAYTEST_ROOT"
cp .local/agri-mac14/paid-complete-city-pcdvojm4/creator/seed.save.json \
  "$OE_PLAYTEST_ROOT/city.save.json"
.local/agri-mac14-close/close05-release/openemperor \
  --data "$PWD/.local/gog-extracted/app" \
  --load-sandbox "$OE_PLAYTEST_ROOT/city.save.json"
```

If the directory already exists, choose a new suffix. Direct `--load-sandbox`
makes that copy the F5 target; `--app-root` is a menu-only option. Preserve the
earned originals. The mature city's lifetime counters already include all seven
raw Foods and meals; a later continuation can consume no new Meat because meals
have priority. Use a new paid city to observe fresh per-kind consumption rather
than interpreting an unchanged mature counter as a missing lifetime receipt.

## Controls and observations

Use visible toolbar buttons when a keyboard layout delivers a different key.
**Help** lists the current tools, **5** selects, arrows pan, **Space** pauses,
**.** steps one paused tick, and **F5/F9** save/load. Use the wheel to zoom;
in-game Z cycles 1×/2×/4×, while menu Z selects
the older Seasons mode. H/? opens Help; PageUp/Down and its buttons navigate.
Scroll inspectors to see lower rows. House PageUp/Down selects
**State / Needs / Goods / Visits**.

| Human check | Actions and expected evidence | Result |
| --- | --- | --- |
| Paid setup and refusal | Road **1**, House **7**, Market **0**, Well **Q**, Ancestor **Y**, Fire Watch **F**. Connect roads and allow real residents/staff. Occupied or unsupported placement changes no funds, IDs or building count. | NOT_RUN |
| Five crops and multiple fields | Food Farm **O**; select that paid Farm, then Wheat **W**, Millet **L**, Rice **Shift-R**, Cabbage **Shift-C**, Soy **Shift-S**. Up to eight active fields share one Farm's labor. Rice needs source fertility100; Soy returns BeanCurd. Inspect each field's independent progress/harvest and the real Grower's source, lifetime ID, phase and cargo. Farm stock rises only after actual return. | NOT_RUN |
| Seasons and water | Observe several full calendar years, off-season suppression, partial expiry and retained stock. **Shift-P** Pump, **R** rotate, **Shift-D** Ditch, **Shift-V** water overlay; verify a connected21-cell supplied network in the accepted scenario. Compare eligible wet/dry growth: four actual wet growth ticks earn one bonus unit, never extra cargo or a stacked Pump bonus. A cut dries affected supply immediately; repaired supply waits for a real refill. | NOT_RUN |
| Fish and Meat | **Shift-F** shore Quay, **R** rotate; **Shift-H** Hunter's Tent. Inspect finite fishing areas and living prey, depletion/regeneration/births, Boat work and Hunter pursuit/contact. Picked cargo is separate from dock/Tent stock; only actual return and unload credits Fish/Meat. | NOT_RUN |
| Seven raw Foods consumed | Follow Wheat7, Millet5, Rice6, Cabbage3, BeanCurd1, Fish2 and Meat4 through source return → physical Market/House arrival → actual House consumption. Record each kind's consumed count, not merely dispatch, cargo or held inventory. All seven must be positive in the accepted scenario. | NOT_RUN |
| Materials and household Goods | Hemp source **N**, field **M**; use **Industry** for Tea Shed/Bush, Lacquer Refinery/Tree and Silkworm Shed/Mulberry, selecting the paid source before its plant. Observe actual pickup/return, Wood+Lacquer→Lacquerware and RawSilk→Silk processing, Warehouse/Market delivery and separate source/input/output/cargo counters. | NOT_RUN |
| Higher Houses and luxury consumption | Read the occupied House's actual current/next needs: FoodQuality, Services, Water and DES. Supply its real requirements and allow paid progression; do not force its level. Tea demand begins at Common10, Silk at Elite14, the Lacquerware/Bronzeware alternative at Elite15 in the supplied Normal model. Require positive per-good Tea, Silk and Lacquerware **House consumption**, beyond receipt or Warehouse stock. For retention, observe20,400 ticks after actual maturity; record shortages, devolutions, fires, residents, Funds and upkeep as well as the highest level. | NOT_RUN |
| Meals and Food Warehouses | **Shift-M** Mill, **Shift-K** FoodShop beside an earlier paid cardinal-adjacent Market. Select Mill, **Recipe grade / Shift-G**: grades1–4 use distinct real ingredients, debit once at commitment and complete through staffed work. Observe Mill→Shop→House meals and actual meal consumption. **4** Warehouse: shared Food32, at most4 per kind including claims/return room. Follow raw Food to Mill/Market and meals to Shop, with no second inventory or House grant. | NOT_RUN |
| Route, staff, fire and full storage | Save first. Cut a future road/ditch segment, pause a source or change available labor through ordinary controls; observe a concrete blocker and preserve begun edges, loaded cargo and return capacity. Fill storage through production. Restore the route/staff and observe real continuation. For natural fire record tick, supply loss, Inspector arrival and recovery; do not alter a save to manufacture it. | NOT_RUN |
| Safe reconfiguration | Select an idle Food field, plantation plant or Pump; inspect its decision, then confirm **Demolish**. For real partial/loaded work choose **Drain**, repair any blockers, wait for settlement and remove explicitly. Retained work/receipt history survives; rebuilding costs full price and creates a new ID. Farms, sheds, Quays, Tents, Mills, Shops and Warehouses remain refused even empty. | NOT_RUN |
| Exact save/load and Recovery | Pause separately at active Grower work, loaded Grower/Boat/Hunter/Food or luxury movement, Mill work, season boundary, broken water and pending drain. Record tick, IDs, cargo, edge progress and stocks; **F5**, **.**, **F9** must restore those values. Continue without a duplicate receipt. Quit, restart the same session root and load paused. With autosave enabled, use **L Load Save → Show recovery history → Open selected** for a real listed checkpoint; it loads the same generation into a separate manual target. | NOT_RUN |
| Picking, zoom and cancellation | At each zoom select visible Farm/Field, workers, Boat, Hunter, living prey, processors and Warehouse. Check intended identity/cargo; covered pixels can select the covering roof. Test small/large windows, panel scrolling, Help, focus loss, resize and release over UI. Cancelled gestures spend nothing and the next valid click works. Record physical Retina/external-display and held-key checks separately. | NOT_RUN |

## Limits and reporting

Rule38 has **82 lifetime building purchases / 58 movement channels**, five
Farms,32 lifetime Food fields and an eight-entry pending/closed retirement
journal. Closed leaves keep history and consume lifetime budgets. Stock-owner
retirement, refunds, stock teleporting and automatic save migration are absent.
Salt, Spices and meal grade5 are unavailable. Timings, yields, ecology, recipes
and unqualified worker/Boat/Hunter artwork are authored; this is not complete
Original-game parity. Paid luxury, shortages and retention need their own
recorded latest-generation observations; older Xia evidence is historical.

Native automated mouse delivery remains **NOT_VERIFIED** until valid delivered
events and their effects are observed. This does not complete a human row.
For a pointer problem, optionally launch with
`OPENEMPEROR_INPUT_DIAGNOSTICS=1` and retain its private stdout separately from
platform stderr; report the actual window size, zoom, raw/converted coordinates
and selected identity. Never infer a DPI correction from bad automation input.

For each failure retain the unedited isolated save and a screenshot:

```text
Commit/build/architecture:
Map, difficulty, Rule/policy/schema:
Tick, window size, zoom, pause/speed:
Building / actor channel / lifetime ID:
Expected and actual counters/behavior:
Exact steps to reproduce:
Private save/Recovery path and screenshot:
Human observation or automation; raw events if available:
```

## Optional Rule39 owner reconfiguration

This is a separate explicit successor; the Rule38 instructions and their old
owner refusals above stay exact. Choose regular **9 Complete reconfiguration**
or `--complete-agriculture-reconfiguration` and verify rule39/schema55 before
using owner Drain/Demolish. The completed MAC15 cold Alpha04 matrix passes
458/458 tests in each of Debug, Release and ASan/UBSan, with separate independent
core and historical checks; see the [executed technical scope](docs/testing.md#cold-alpha04-matrix-and-independent-checks).
These results are separate from the existing Rule38 matrix and complete no human row.

The bounded Rule39 native smoke observes actual Cocoa/Metal menu9, an empty
Chengdu start, the owner Help guidance and exact loaded-cargo F5/F9. Its selected
Alpha02 Release binary has unchanged production source for the Alpha03 candidate.
Native pointer selection remains **NOT_VERIFIED**: visible cursor motion reached
the requested owner locations, while SDL button events arrived at `[0,0]` and
`[57.80078125,0]` with no selected building. No native owner Drain, removal or
rebuild was performed. That smoke does not complete any user observation below;
see the [exact evidence scope](docs/testing.md#scoped-rule39-native-keyboard-help-and-persistence-smoke).

For your own owner test, select a genuinely empty owner first, cancel its
confirmation once, then remove and rebuild at the normal price with a new ID.
For a productive owner, use the inspector's actual child/cargo/recipe/stock
reason, drain each child first where applicable, and wait for physical settlement.
Verify F5/F9 before Drain, during a real return and after removal/rebuild. Record
any stuck route or incompatible remaining stock as observed; do not discard it.

The eight-row journal includes children and owners, and removal retains all
lifetime body/channel quotas. Use a session with remaining journal and
construction capacity. A full58-channel city cannot reclaim those lifetime
channels by demolition. Mill raw ingredients require ordinary processing before
Drain. All user observations in this section remain **NOT_RUN** until performed.
