# Testing OpenEmperor

Use the current source and your own original game files. Record the source
revision, dirty-worktree status, map, profile, rule version and save schema with
each result. A display version alone does not identify the behavior tested.
OpenEmperor saves are JSON documents; original Emperor savegames are unsupported.

## Agriculture final integration and human retest (Prompt11)

The current explicitly selected contract is Rule42/policy3/schema58, menu6 /
`--hemp-reconfiguration`. Prompt11 adds paid integration QA and the executable
[human checklist](../HUMAN_PLAYTEST.md#aktueller-einstieg-und-build-bindung),
preserving all30 supplied titles/order,17 issue mappings and open human fields.
It changes no World rule, schema, price, default, saved authority or Original
admission. Measurements use base `1fe8448d2c677477eb142e539ba157cde77cf9c5`
plus the reviewed Prompt11 freeze; later handoff-only documentation is not a
new compiled runtime. Human acceptance remains **NOT_RUN**.

The maintained full Alpha02 completes **PASS/full_data**, with no skipped
cases or altered individual deadlines:

| Stage | Actual result |
| --- | --- |
| Debug |561/561 PASS;0 skipped;2731.454s |
| Release |561/561 PASS;0 skipped;2283.390s |
| ASan/UBSan |561/561 PASS;0 skipped;15889.557s |
| General-profile endurance |100000 ticks and12 real JSON roundtrips in each configuration |
| Render stress / sessions |3000 pure frames each Debug/San;100 menu sessions; owned resource checks pass |
| Original-data side checks |PASS; nine used Original files remain unchanged |
| Maintained driver |PASS;21193.667s; packaging not requested |

This is a new complete test execution on the three previously completed
Alpha01 builds, **not a new cold build**. The private output-only hook moves
visual output to admitted OE61/OE62 subdirectories; the full registry records
only the Field test output-argument substitution in each configuration. Compiler
flags, case commands/properties/TIMEOUTs and gameplay remain unchanged. The
three-job arm64 builds retain assertion-enabled `-g1 -O1` for Debug/Sanitizer
and ordinary `-O3 -DNDEBUG` for Release. ASan/UBSan halt on error; Apple's
LeakSanitizer is disabled (`detect_leaks=0`), with owned resource checks separate.

The **outer Alpha02 runner remains FAIL**. After the maintained driver returned0,
its byte-order guard rejected the sanitizer compilation database. A separate
read-only provenance closeout is **PASS**: all2977 unique
`(directory,file,output)` keys per configuration have exactly equal complete
records. Debug/Release databases are byte-equal; only46 sanitizer array positions
are reordered. All1140 executable/archive payloads and the generated
BuildInfo/Version bytes and modes remain identical. Every source, Original,
prior-proof, native, criteria and input guard passes. The closeout starts no
tests or builds and does not rename the failed outer receipt. The outer run's
21203.040243s is distinct from the maintained driver's duration.

Independent current-library measurements pass74/74 in **each** Debug, Release
and Sanitizer:46 parity,18 corrected_bug,6 unverified and4 unsupported cases,
with117 current bindings. Portable reports equal the published
`core-parity.json`, SHA
`fcf86da0161413308a706237dc1602afd9f04707baa614007f1724cea92a2fb8`;
only current fingerprints differ in the raw measured reports. Historical
Debug and Release comparisons separately pass62 profile1–10 files and246
Rules24–35 artifacts, including137 paid saves, with literal bytes and all
guards unchanged. No sanitizer historical-library run is claimed.

The final read-only **three-configuration artifact audit passes**, with all
input bytes/modes/mtimes unchanged. Each configuration has the full561-case
registry/JUnit and eight independently earned Creator/Replay proof families:

| Family | Canonical checkpoints per process/configuration |
| --- | --- |
| Rule36 reconfiguration |20 |
| Rule39 owners |36 |
| Rule40 Salt/Spices |11 |
| Rule41 A–E logistics |23 |
| Rule42 Hemp |14 |
| Rule42 bootstrap |15 |
| Rule42 mixed city |26 |
| Rule42 type lifecycles |146 |
| Total |291 |

All canonical/roundtrip payloads and declared plan/command/work extras match
literally between Creator, Replay and configurations. The first four families
also match90 retained historical checkpoints. Actual retained Recovery
payloads, sequences and metadata are checked before handling their opaque
random filenames; filenames are not assumed stable. This artifact audit is
read-only, not another simulation or native/human run.

The isolated lifecycle proof first passes13 fresh cities,146 checkpoints per
process and22 full-price new-ID rebuilds (102.899848s). It exercises genuine
work, loaded obligations, settlement and the supported Food/plant/Pump/
Quay/Tent/Mill/Shop/Warehouse lifecycles within unchanged8-journal/82-body/
58-channel limits. Hemp has its separate14-checkpoint proof family above.
Protected Mine/House/Watch/service classes do not become
universally removable. The bootstrap includes real paid and Empty controls;
the no-Watch natural-fire control is not a protected-city success.

The corrected Mixed03 proof passes two fresh processes and26 whole canonical /
Recovery checkpoints each: actual maturity45736 and20400 further ordinary ticks
through66136. The original50000 maturity ceiling and70400 maximum,60 bodies,
58 channels and288 installed workers remain fixed. Only ordinary controller
choices and an upfront House3/5 site swap change after the preserved failures:
resume the core after actual A–E, future Warehouse policies to Houses, then
steady Grade4 after all five grades are already proved. Loaded trips and
committed batches retain their physical authority.

Declared occupied House1 receives and later consumes all seven raw kinds; the
last first-kind use is Bean Curd at33853. Grades1–5 have actual arrival/use at
concrete Houses2/5/28/7/6. Luxury arrival → own current-row consumption is
Tea/House3 Common10:28092→28141, Silk/House27 Elite14:26852→26968 and
Lacquerware/House27 Elite15:27372→45736. These are no FIFO-portion claims.
All33 predeclared core owners remain operating, fully staffed and nonburning
through the20400 continuation, and all14 occupied Houses record actual Food
arrival and consumption.

The same continuation records119 downward house-type transitions. There are
700 scheduled Food consumption attempts:381 portions consumed and319 empty
attempts (19–29 empty per House), alongside384 new Food arrivals. Separately,
1485 of5600 actual phase39 evaluations have unmet current needs; those counts
are not unique deficit episodes. House3 is Common10 for6936 ticks (34%);
Elite27 is15 for5558 ticks (27.25%) and ends at12 with15 residents, with a
minimum actual population of10. This is not an abandonment claim or
uninterrupted high-house retention. Final Funds−14011 equals12000−3939
construction+24596 tax−46656 installed upkeep−12 import. The continuation
alone earns13641 tax and spends14400 upkeep (−759), with no construction/import
delta. `economic_stability` remains **NOT_ESTABLISHED**.

Earlier failures remain failures: first joint run **FAIL8/9**, solely Mixed42
not mature by50000; Mixed02 **FAIL**, missing TeaCommon10; and Alpha01 overall
**FAIL**, Debug560/561 with one private Field output-root refusal and0 skips.
All three Alpha01 cold builds completed, but its Release/Sanitizer CTest suites
and later driver stages were NOT_RUN because of fail-fast. The first historical
artifact preflight also remains FAIL: its private auditor assumed one fewer
`recovery/` directory. The corrected Debug/Release291-checkpoint and old90-
checkpoint preflights are scoped intermediate passes, not substitutes for the
final three-configuration audit above. Failed outputs/materialized copies,
old receipts and all immutable inputs are retained.

Exact private evidence is under `.local/agri-human-20261203/run-01/`:

| Receipt | SHA256 |
| --- | --- |
| `alpha-p11-02/alpha-report.json` — maintained PASS | `0ebe4a7ff68712f1ddf544ef2ab8ab8dad87a03c9dc1be937830a1a4ba440731` |
| `alpha-p11-02/verification.json` — preserved outer FAIL | `30bf0eda3708019e523dfee6338bacd7a5287cd057716cba4b9012082baa7019` |
| `alpha-p11-02-provenance-closeout-01/verification.json` — read-only PASS | `377c75c0ef5c3d14d2694d3176e2e80b95c2c35a3831bfa657cd56c9db768fbc` |
| `final-acceptance-bytes-p11-01/verification.json` — three-config PASS | `4fae5e1405ea38efe3eecdcd778c53261e1605275803211e42d7c1938b6aa006` |
| `core-p11-debug-01/verification.json` | `1381904114cf2cc389b2de46d0d8c4a64e1a03eb8ffd89d7b2b6f947a1da2daf` |
| `core-p11-release-01/verification.json` | `c89ac1bbe9d10228162999f6294fc9368dc4e179b133a16e93ce214b9ce560f3` |
| `core-p11-sanitizer-01/verification.json` | `75edef51be2dbbb25668038b35d8b97dbd3f1d4291793e28ed47f03c6e649d15` |
| `historical-p11-debug-01/verification.json` | `b4b86454f83c56e1622005510f7ea1f611ee9fd3eb6a10a7716b3e138d7c43b5` |
| `historical-p11-release-01/verification.json` | `6e8706881e5083d41ac1749c4cec89e98c96b99060642f21f0b648b4f3fa95f8` |
| `checks-p11-lifecycle-isolated-01/verification.json` | `40146a741aa5521528b7f02f581494c388a8a31fce84deb5649b64640f3c150f` |
| `checks-p11-joint-01/verification.json` — FAIL | `37e5d6e0a7c40b15ea8ad54974fe2274352c891c9588544dbea1b127f4c5b7fc` |
| `checks-p11-mixed-02/verification.json` — FAIL | `c98db2fad820b9cc06562bac06d4969e1fa675397a09257050e56b985c74931e` |
| `checks-p11-mixed-03/verification.json` | `545f9a45fb03f1145f520c58cdc1fedd0123386eaad8c54259f586ce65d2e78c` |
| `alpha-p11-01/verification.json` — FAIL | `3868a9c9d8b2898d1758ea7da2a343a1e75b1f6ba6755313caf7ee99a92d6e72` |

The final Main executable/native handoff is produced **after** this handoff's
merge and bound at the stable external `final-main-handoff.json` path described
in HUMAN_PLAYTEST.md; no future commit/hash or final Prompt11 native PASS is
invented here. That native scope is currently **NOT_RUN**. Earlier actual08
and10 native resize observations remain historical;09 did not execute a native
resize. Native mouse/Inspector wheel remain **NOT_VERIFIED** after the external
input-bridge failure. All human fields and distribution acceptance remain
**NOT_RUN**. Original data stay external/read-only; own QA bundles contain only
own executable/launcher/plist and17 official metadata JSONs, not proprietary
data. Scripted/native evidence grants no universal Original parity or advance
human acceptance.

## Agriculture human-start correction

The first post-playtest correction preserves Rule41/policy3/schema57 and all
historical start defaults. The normal setup now shows the actual map,
difficulty, generation and Paid/Empty choice used by the existing World factory.
The updated [start instructions](../HUMAN_PLAYTEST.md#aktueller-einstieg-und-build-bindung)
use the menu; a fresh direct `--advanced-food-logistics` start remains paid.

The fresh arm64 Release build passes all six selected menu/View/CLI checks in
17.87 seconds, including actual paid purchases, an explicitly empty Hard city,
exact F5/F9, historical generation controls and rejected CLI combinations.
The initial new-test compile failed on a string/path fixture mismatch; its
corrected build and the complete six-case run pass. No deadline was changed.

Actual native Cocoa/Metal/SDL3.4.14 views separately show Normal/Chengdu Empty
and Paid starts. Their F5 documents both retain41/3/57 and tick0: Empty has
zero paid bodies, zero residents, zero construction and12000 Funds; Paid has
19 bodies, zero residents,1404 construction and10596 Funds. The selected
executable SHA256 is
`35fb5c79c40e8f41e040cd7ee4a0241c3d7caba2df60850c110b70212010d7c4`;
its build identifies base45b38e65a334 plus these reviewed source changes.
Own app quit normally; full source/build/Original/bundle guards pass. Private
logs, JUnit, actual saves and run identity are under
`.local/agri-human-20261203/run-01/`. The69 retained input records have zero
overwrites. A requested menu click at screenshot(300,420) instead arrives at
SDL(606.9453125,354.0078125), so native automated mouse remains NOT_VERIFIED.
Keyboard/native and scripted mouse evidence are separate; human and distribution
acceptance remain NOT_RUN. The later ten prompts are not covered by this check.

## Agriculture grouped tools and stable controls

The second human-playtest correction groups Rule41's existing tools into
City/services, Agriculture, Food/logistics and Materials. Ten tools per page,
fixed controls and a scrollable active-tool explanation share the existing
input path. Rule40 and earlier retain their toolbar paths. No World rule,
inventory, price, admission, timer or save field changes.

The final focused arm64 Release run passes all six registered checks in
`checks-p02-02`: Help/layout, ordinary advanced-logistics View, legacy software
View, input coordinates, menu boundaries and Sandbox input. Actual simulated
pointer events reach all60 actions at900×600,1680×960 and1920×1080; independent
layout cases also cover1100×700, density1/2, panel open/closed and page limits.
They preserve full World snapshots, prepared routes, running clock selection,
F5/F9 and cancellation across map/UI/focus boundaries. Receipt SHA256:
`f63d9399de4cf3d6f7931631d2086fca5e40455e2bcd2cda87472e4b338f6cdf`.

An initial six-case pass was followed by actual native review, which found
Road's generic title "Action". The title and regression were corrected; both
the initial evidence and the complete corrected run remain retained. Matching
native Cocoa/Metal/SDL3.4.14 views show the four groups, updated Help, corrected
Road card/context and fixed UI text at1×/2×/4× map zoom in1100×700. They load
the exact same paid Starter as the before-view; final F5 remains byte-equal,
SHA `a755288b5f7655ba3e35ef3bdd25dcfde2883505467f26e143693028c570ffe5`.
The corrected executable SHA256 is
`2df0448e3cd00f152181ebc1e460ca56ddd6dddfc75a7c5318dcf03f0571c1c8`.
The39 retained events have zero overwrites, tick0 and command sequence87.
Own app quit normally; source/build/Original/bundle guards pass. Native receipt
SHA: `f553ed93bbe4a7099aaf7d65d6d6dfd76a899a0df48632acb59e8be3b97bbf2a`.

Private evidence is under `.local/agri-human-20261203/run-01/`. Pointer delivery
remains NOT_VERIFIED: requesting pager(966,522) again delivers stale
SDL(606.9453125,354.0078125) and selects the Pottery Inspector. No guessed
coordinate correction is introduced. Native resize is NOT_RUN because the
current accessibility tree exposes no window zoom action; a failed action is
not resize evidence. Scripted window coverage is separate. Human and
distribution acceptance remain NOT_RUN; follow-up03–11 are not covered here.

## Agriculture production inspection

Rule41's normal production view now leads with operation, actual assigned /
required staff, city workforce, source stock, activity and the next step. It
keeps simultaneous blockers, real field links and all twelve typed Food
stock/incoming/return columns. F1 retains technical provenance; Ctrl-O / Ctrl-N
select existing Food / Hemp Farms. The existing reconfiguration visual cache
now also admits41 through its shared lineage predicate; Rules35 and older
still return an empty cache. No World rule, saved state or production changes.

The final focused arm64 Release run in `checks-p03-03` passes9/9 registered
checks in6.09 seconds: visual state, current View, Help/layout, seasonal and
calendar presentation, physical Growers, visual presentation, input coordinates
and Sandbox input. Actual paid cases earn missing-field/zero-staff states,
fully staffed seasonal rest, Rice work, five harvest-work ticks, loaded return,
source receipt, positive Hemp stock, Hemp4/Pottery/empty courier names and mixed
Food. Field/F1/scroll navigation preserves full snapshots, routes and selected
clock/speed; loaded F5/F9 is exact. Historical lineage controls remain included.
Receipt SHA256:
`75c4a6ac5bfd1be788c929be6228a0a3f2d1b17979c9ac90bb54e4ce6c76f40e`.

The first new state test incorrectly left one real Farm road entrance intact;
its failure is preserved. The corrected test removes and repurchases every
actual entrance through ordinary paid commands, with the strict assertions
unchanged. A subsequent9/9 pass preceded native review, which found technical
Hemp copy in the normal next-step text and a late material-stock summary. Both
were corrected and covered by the final complete run above.

Matching native Cocoa/Metal/SDL3.4.14 views at1100×700 display Hemp35 stock1
before activity, actual FoodFarm28 work70/80 and FoodFarm30's loaded cargo1
separate from its existing source stock. Normal owner selection and F1 details
are visible; the borrowed earned41 checkpoint remains an old gameplay proof,
while this is a fresh inspection of the changed executable. Its SHA256 is
`f2ae7a7f1a9a65ade734fc5711726400ebf6f2964bd1eed4c628616c4fed8276`.
Final F5 is byte-equal to the source checkpoint, SHA
`c25263c57131b3eb92bad8b3fbee2d7d3ce992bfd24bd759843362ed0c37dc4c`,
at tick25485 / command sequence210. All43 retained native input records have
zero overwrites. Own app is closed and source/build/Original/save/bundle guards
pass. Native receipt SHA:
`a6b0c8f664b8c97a092b80216c603e8635cc3ab9c872c7ac21f9220e9bf7e092`.

Evidence remains private under `.local/agri-human-20261203/run-01/`. Native
mouse/field links/Inspector scrolling remain NOT_VERIFIED: requesting an
Inspector scroll at(955,275) delivers stale SDL(606.9453125,354.0078125) and
zooms the map. No coordinate workaround is introduced; scripted event tests
remain separate. Native resize, human and distribution acceptance are NOT_RUN.
Follow-up04–11 are not covered by this focused result.

## Agriculture field placement

Rule41's field/plant tools now retain a deliberate parent separately from
Inspector selection. Automatic Food selection remains automatic after purchase.
The prepared World query uses full ordinary validation, shared unchanged
Food/plant/Hemp geometry and the same lifetime body/channel accounting. Neutral
blue range cells grant no placement; the current candidate retains actual
terrain, occupancy, current/begun actor, capacity, fertility and Funds refusals.
No gameplay rule, schema, saved layout, price or historical admission changes.

The final focused arm64 Release run in `checks-p04-03` passes14/14 checks in
8.05 seconds. Paid cases cover explicit repeated placement and8→9 refusal,
canonical ties/full-parent fallback/all-full16-of32, closed versus active
children,32 lifetime purchases, clipped source-grid geometry, Hemp cardinal
binding, plantation ambiguity, Rice99 refusal and real Grower current/begun
claims. View cases cover five parent contexts, successful/refused purchases,
UI/focus/tool/pan/zoom cancellation and actual SDL window resizing discovered
by rendering before its window event. Full snapshots, routes and clock remain
exact. Historical Hemp/plantation World and saves, multi-field, reconfiguration,
safe demolition, input, Help and the core evidence contract all pass.
Receipt SHA:
`c66124ea81430c2f4eb23bc89c905ab5c79852c8a921b159a32a8c8e2f6379b4`.

Initial failures are retained: the old Road scroll cue was restored, the new
Grower test received a genuinely paid distant Field, and a duplicate pause in
the Fish/Meat accounting fixture received a real intervening resume. Assertions
and waiting bounds stay strict. The fixed reviewed-header test also explicitly
includes the new geometry helper and retains changed/missing/symlink refusals.

A fresh independent Release comparison passes74/74 with the matching archives.
The published `core-parity.json` differs only in its111 current source bindings;
all numerical observations, classifications and other evidence are literal-equal
to the previous report. Public SHA:
`0c1bbe4b9dc7326d9ec76ab2eeb6e857b53099b69fa488113e8fe1517f0e2ac9`.
The initially absent default study directory reports SKIP; the succeeding actual
comparison uses the existing independently pinned study mirror explicitly.
All twelve compared archive hashes remain exact after the final UI build.

Native Cocoa/Metal/SDL3.4.14 views at1100×700 show Explicit Farm8, deliberate
Automatic→Farm8 without binding, complete parent-control labels and neutral
range versus an actual occupied-cell refusal. UI text/controls remain fixed at
1×/2×/4× map zoom. The executable SHA is
`38c82b24f899296b9014154a3ccfc2e8502f0282d93dc1e5d35027cb1bafec2b`.
The first direct launch exits normally on Escape with no gesture; F5 is not
claimed for that attempt. A second fresh launch writes the complete checkpoint
byte-exact through F5, SHA
`a755288b5f7655ba3e35ef3bdd25dcfde2883505467f26e143693028c570ffe5`,
at tick0 / sequence87. Both own apps are closed;36+23 input records have zero
overwrites and all source/build/Original/save/bundle guards pass. Native receipt:
`9ba37184e7cd4774e6e768d070512ea082cf728a95cb8b7bf43cd087cd4248b1`.

Private evidence remains under `.local/agri-human-20261203/run-01/`. Native
mouse construction remains NOT_VERIFIED because of the recorded external input
delivery mismatch; scripted paid clicks are separate. Native resize, unassisted
human and distribution acceptance are NOT_RUN. Follow-up05–11 remain separate.

## Agriculture shore placement

Pump and Quay previews now consume the same bounded, read-only validation
result as paid construction. Body, intake water, land, dock and Pump outlets
have distinct symbols; failed and not-yet-evaluated checks remain distinct.
Only actually reached predicates produce facts. Exterior Pump intake water
does not become an exclusive claim, and Pump does not acquire Quay's separate
flat-height condition. No gameplay generation, save authority or default changes.

The focused arm64 Release run `checks-p05-03` passes17/17 in25.38 seconds,
including all four positive/negative orientations, actual current/begun Grower
claims, signed heights, exterior-water bridges, historical saves, irrigation
productivity and scripted View geometry/gesture cancellation. Receipt SHA:
`d034e70e9977cd8f2a6cd0fc702979dd476366feb4c2268e925a70d51bd8bd01`.
Initial invalid synthetic permission combinations and an overlapping paid test
Farm/Road layout were corrected without weakening World admission or assertions.
A QA-only repeated fresh-file write was also corrected; its failed run is retained.
The rebuilt CLI and strict core evidence contract pass2/2 in0.89 seconds.

Fresh supplied Chengdu evidence is under private
`.local/agri-mac17/ctest-shore-95f69a69b50648f2a48da59e35f4ebb9/`.
All four orientations have actual legal sites: Pump counts24/4/31/9 and Quay
counts18/4/26/9. The paid scene uses Pump(100,139), orientation3, Quay(107,134),
orientation0, and32 connected ditches. Actual wet work earns irrigation bonus;
seed cut/repair and Pump pause/resume retain dry boundaries until real refill.
Boat1 earns and returns four Fish, unloads once, and actual carts deliver them
through Market to House1's consumption. Real crop return completes at tick1737.
Independent Creator/Replay processes match all19 complete canonical checkpoints,
commands, observations and actual Recovery publications. Original inputs remain
exact. Result SHA:
`6c90b06338172b55979803022e6e630a2868b9899063f12005a1a76eda1e1fde`.

A fresh matching-library comparison passes74/74; only the113 current source
bindings differ from the previous public report. Numerical observations and
classifications remain exact. Public SHA:
`7ce684930e0dba715f3aa75465e4415c3d0e68f0cb6dfcc0524b403444ba0306`.

Native Cocoa/Metal/SDL3.4.14 inspection shows Pump/Quay role symbols, rotations,
specific refusals and stable UI at1×/2×/4×. The executable SHA is
`52fd5e9a3b569e19de020b5bbe51e503b44886b1675d1725c43634fdce198cbc`.
F5/F9 preserves the complete earned loaded-Boat checkpoint at tick352/sequence111,
SHA `d1207fc845cd8bc665b6ede855fee5855a850bfa45a849208c67b16dd562b865`.
All51 native records have zero overwrites; the own app is closed and all guards
pass. Native receipt SHA:
`e9f48ad1916f724a2798237d7e35ee0e7182483927d99cb8a07813724c0cc3c0`.
Legal native mouse construction remains NOT_VERIFIED: requested(300,250) again
arrives at SDL(606.9453125,354.0078125). No offset workaround is introduced.
Native resize, human and distribution acceptance remain NOT_RUN;06–11 are separate.

## Agriculture processing and routing controls

Rule41 adds prepared, owner-specific normal Inspector actions for all five
recipe grades, licensed gateway selection, finite Spices orders and targeted
Warehouse/Shop future routes. Current recipe commitments and loaded trips stay
separate. Processing previews use complete ordinary validation and the shared
eight Shop2×2 origins beside a Market1×1; neutral focus cannot choose a different
parent. Salt's lifetime two-purchase quota, sixteen-portion deposit, body/channel
budgets and Funds now have distinct explanations. No rule/schema/default,
quantity, recipe, price, capacity or historical admission changes.

The final focused arm64 Release run `checks-p06-03` passes66/66 in31.32 seconds.
It covers actual mouse grade1–5 controls, Shop purchases, clipping/resizing,
pending gateway state, real loaded Shop/Caravan inspection and route changes,
all41 World scenarios and five Save scenarios, historical Food processing,
Warehouses and Salt/Spices, Help/input and the strict core evidence contract.
Every grade is tested through both Shop→House and Shop→Market→House with actual
distinct input debits, a genuinely paused committed batch, exact staffed work,
physical arrival and later consumption of that grade by the concrete recipient.
Receipt SHA:
`e17e5938a4ef4d81a0169eb7ccbc9e5021ee6197ada3847e4174f47a8ad57083`.

Initial failures remain retained. A new closure fixture now earns an actual tick
before removing its earlier Shop, respecting the unchanged historical same-tick
parent-proof limitation recorded in [known issues](../KNOWN_ISSUES.md). A genuine
Funds-shortage fixture buys the same5964 Roads outside initial wildlife cells;
no actor guard, money assertion or World admission was weakened. Two new
indentation warnings were corrected; unrelated existing warnings remain.

Fresh supplied Chengdu evidence is under private
`.local/agri-mac17/ctest-paid-city-21f9366fc1de45c49f423c68dcd89dfd/`.
Creator/Replay pass all23 canonical/Recovery checkpoints and two exact20400-tick
post-maturity continuations. All twelve Food kinds are actually consumed; Salt,
prepaid Spices, Warehouse relays/direct Houses and both Shop routes remain real.
An independent receipt audit binds the following actual events. Each listed
House consumes one portion of that grade at the final column's recorded event.

| Grade / staffed work | Mill completion | Shop input | Market input | House / arrival | House consumption |
| --- | --- | --- | --- | --- | --- |
|1 /20 |4594 |4678 |4693 |3 /4703 |4936 |
|2 /40 |5304 |5388 |5403 |6 /5458 |5752 |
|3 /60 |11752 |11836 |11851 |2 /11871 |12280 |
|4 /80 |13589 |13673 |13688 |8 /13852 |13912 |
|5 /100 |21584 |21668 |21683 |7 /21753 |22072 |

Grade5 uses three actual raw kinds plus one Salt and one Spices. Audit SHA:
`530804dc81e4a0a6664d7700cbb34ffba8f5740815b941b1f8be69dd63ee7448`.
All23 newly earned canonical checkpoints also match the earlier reference bytes.
The actual acceptance executable remains SHA
`87325d28cb4a05601b39066806b11b030718c5823e2e2b7d02b37f2eb4ad5a07`.
Final Funds are−6270:12000+8097 tax−2611 construction−23744 upkeep−12 import.
This is not financial stability, luxury House-use proof or a human result.

The fresh matching-library comparison passes74/74 with unchanged numerical
results and114 current source bindings. Public report SHA:
`ab0f48dc2d184a090c93a6c28b00cdc63ba6b7eaaf05b5ff4ec0b288af9ff50e`.

Native Cocoa/Metal/SDL3.4.14 inspection shows actual Mill, Mine, Warehouse and
Shop owner contexts, stock/staff and finite Salt facts. The executable SHA is
`a12e3b2161b7d4458b7f8dfea0a9d7923af3da26874f96ac4fb626548aaee16b`.
One ordinary keyboard Shop future-route change leaves the loaded Courier9
transfer1, targetMarket11, Grade1 cargo1 and begun edge exact. F5/F9 matches the
entire expected canonical document at tick4679/sequence179, SHA
`8891d9d2da75287607b04102a78be8622722033db0d7bba1d8cd1e9d97cf3d43`.
All65 retained native records have zero overwrites; the own app is closed and
all source/build/Original/save/bundle guards pass. Native receipt SHA:
`82aa65b14e8bcffb6743ce81badb070d34c9ec0e8054735620c22e65db0d51ac`.
Native mouse recipes/routing/Shop construction and Inspector scrolling remain
NOT_VERIFIED because of the recorded external input bridge limitation. Native
resize, unassisted human and distribution acceptance are NOT_RUN;07–11 remain separate.

## Agriculture readable building presentation

Rule41 now gives Hunters Tent, Salt Mine, Mill and Food Shop distinct own
procedural bodies, matching prepared previews and visible-pixel picking.
Original registration remains unqualified. Paid footprints, front-cell anchors,
painter order, World authority and all earlier generations remain unchanged.
Four preview meshes add the bounded CPU allowance `4 * sizeof(AgricultureMesh)`;
there are no additional textures or asset-budget increases.

The final focused arm64 Release run `checks-p07-04` passes14/14 in11.46 seconds,
including48 readable building/phase/zoom raster cases,432 existing Actor cases,
actual paid four-building View selection, transparent air, front/back overlap,
all four normal tool previews at1×/2×/4×, resize, exact snapshots/routes/clocks
and prepared-frame/resource checks. Receipt SHA:
`ff47922cd35420b4f0cb579ff074425457152e2a4175af2963cc874d8a0a9c33`.
The retained initial failures found a test expectation missing the established
one-display-pixel bounds envelope and a real Select→same-tool/same-cell preview
cache defect. The fix invalidates cleared cache keys and requires a payload;
strict pixel assertions remain. An additional private report-audit field-shape
error is retained separately from its passing actual capture processes.

The same genuinely earned Rule41 city at tick25485/sequence210 supplies all
four subjects. All twelve before and twelve final after images were opened,
along with the three own-building contact sheets. The final strict capture
receipt `after-p07-03` passes all four subjects, three zooms and3000 pure frames
per subject, exact F5/F9/single-step replay, actual pixel picks and unchanged
source/Original/input/metadata guards. SHA:
`e00a8a742dca20d4a631d1cc6f424f14e287af2aa35b602129ee51ff13a77f1e`.
The Mill's real5×5 body naturally exceeds the viewport at4×; no anchor or camera
compensation changes its footprint. Tent/foreground-House occlusion is retained.

Native Cocoa/Metal/SDL3.4.14 views were opened for all four buildings at1×/2×/4×.
The executable SHA is
`0b72e0fadbeead571c7079e604ab1250ef4a20aa955f7095e4cc76f9120746a0`.
F5 preserves the whole earned canonical document, SHA
`c25263c57131b3eb92bad8b3fbee2d7d3ce992bfd24bd759843362ed0c37dc4c`;
one real single-step reaches25486 and F9 returns paused to25485 with sequence210.
All79 native records have zero overwrites, the own app is closed, and all
source/build/Original/save/bundle guards pass. Native receipt SHA:
`e8276a0c06ef6627241a831f1baba902a02cad7d7daaf2391ec31c310afbccb3`.
Native mouse selection remains NOT_VERIFIED: requested(344,248) arrives at
SDL(606.9453125,354.0078125) and selects Watch14 instead of the Salt shaft.
No coordinate workaround is introduced. Native resize, unassisted human and
distribution acceptance remain NOT_RUN;08–11 are separate.

## Agriculture actor presentation

Rule41 now includes actual Salt couriers and Spices caravans in the existing
prepared Actor presentation. Their own blue/white low trolley and red/beige
high rack distinguish physical cargo from reserved imports. Existing Food/Hemp
Growers, plantation workers, Food couriers, boats, hunters and prey retain their
actual identities, saved movement and existing visual contracts. Normal Actor
inspection shows owner, current task/leg, retained target, real cargo and
reservation separately. Prepared routes use saved segments only. No World,
production, clock, save-generation or asset-authority change is introduced.
Original animation registration remains unqualified.

The final focused arm64 Release run `checks-p08-03` passes16/16 in64.04 seconds,
including288 new renderer cases alongside432 existing Actor and48 building
cases, actual Salt/Spices lifetime transitions, transparent/stale-frame picking,
paused/running selection, resize, exact loaded F5/F9 and bounded pure frames.
The retained initial13/14 failure came from a test-camera helper exhausting its
1000-iteration bound while moving two long axes consecutively. Simultaneous
ordinary axis input fixes that helper; the1000 bound,1e-6 camera precision and
World assertions remain. The corrected14/14 run and final16/16 run are separate
receipts. Final SHA:
`cda9e3c1585d11a149493c7d87fb98b032357c80e08627ed956a8c926a4402ce`.
The final inventory also executes the unchanged default paid A–E Creator/Replay
city:23 canonical/Recovery checkpoints and two20400-tick continuations pass.
All23 Creator saves remain byte-identical to the Prompt06 reference. Its signed
debt and missing luxury use do not establish economic stability or the later
mixed-city acceptance.

An optional `--actor-proof ABS_SAVE` on the existing advanced-Food acceptance
tool uses the actual prepaid-Spices checkpoint at tick13912, then pays for one
Road and a second Salt Mine through ordinary commands. A separate Creator and
Replay observe Salt cargo1 at14012, actual Mill credit and empty return at14076,
and source settlement at14161. All three canonical and Recovery payloads match;
source bytes, finance and physical cargo are preserved. Proof receipt SHA:
`bcc94c92e0d191bbc1c4f2c4a98e42f8a2366444129a4a20b8150054df03e583`.
The default A–E and shore acceptance paths are unchanged.

The first scripted-software image run remains overall FAIL:8/10 cases pass,
while birth-position Spices and meal couriers are hidden by real roofs. All24
passing images and three own-renderer contact sheets were opened; dock-boat,
source-Hemp and plantation occlusion remain qualified. Six subsequent free
positions earned through ordinary native steps/continuation or the paid Salt
proof pass strict1×/2×/4× visible-pixel picking,3000 pure frames per subject,
literal F5 bytes, cold F9 pose and single-step replay: Salt cargo1, empty and
loaded Spices, Wheat Warehouse courier, working Boat149 and Antelope57. All18
new images were visually reviewed. Capture receipt SHA:
`eed78b975987e1f2a58eed1368db3a200c31442930e52f6dc2427cede2a55020`.
The free-image inspection receipt is
`77ea42ab56964b083e7da79328ea3cf2212240711d0a779d29b620b82dc763cf`.
Exact Wheat1 remains Inspector-dependent; small1× details and the actual
Spices/animal and Boat/dock overlap retain their stated limits. These are
scripted SDL software results; no depth override or foreground relocation is used.

Five fresh private Cocoa/Metal/SDL3.4.14 probes use executable SHA
`301347f998b3b0409da3cd81f9956d4af1e3ecae01a2aeb4533a42bd127d6139`.
Actual resize1100×700→5055×1378→1100×700 leaves the original complete F5 save
byte-exact. Ordinary steps earn loaded Hemp at25538, empty Spices at14037,
loaded returning Spices at14178 and Wheat transport at2081. Boat149/Hunter48/
Antelope57 at45885 and free Salt33 at14012 are visibly examined at all three
zooms. Salt moves at14013 and F9 restores the same14012 identity/cargo/pose;
other loaded probes likewise restore their saved paused tick. Source-Hemp is
partly hidden by Farm artwork; it is not mislabelled as the adjacent goods cart.
The2081 city really burns after2000 and is not a bootstrap PASS. All five own
apps are closed;158/295/73/283/39 retained records have zero overwrites and
all source/build/Original/save/bundle guards pass.

Native mouse selection remains NOT_VERIFIED: distinct Grower, Boat, Hunter and
prey click requests arrive at the same stale SDL position
(606.9453125,354.0078125). Actual keyboard camera/zoom and resize observations
are separate from native mouse acceptance. Human and distribution acceptance
remain NOT_RUN. Private receipts and images remain under ignored `.local/`;
no Original pixels or private saves enter Git or bundles.

## Hemp reconfiguration (Rule42)

Explicit Rule42/policy3/schema58, marker `authored-hemp-reconfiguration-v1`,
revision1, is selected by menu **6** / `--hemp-reconfiguration`. It retains
Rule41's economy and adds at most two Field-binding epochs, safe Hemp Field /
Farm Drain and retirement. Closed work, physical returns and earlier receipts
remain authoritative; replacement purchases pay full price and never release
the two lifetime Field / Farm quotas. Historical generations do not migrate.

The final arm64 Release run `checks-p09-07` passes48/48 in104.53 seconds:
nine Hemp World cases, four Save cases, View/CLI, actual supplied-source Hemp
Creator/Replay and the selected historical/regression checks. Receipt SHA:
`1b70665236af3f2da426f12139c2cd4352e54eb32448e63efb7575c18702c00a`.
Paid cases cover unused/partial/ready Drain, loaded return after pause, road cut,
staff loss and natural fire, full recipient backpressure and real evacuation,
both empty Inspector legs and retained idle history, local irrigated epochs,
old receipt/new binding, hostile JSON/Recovery and the narrow same-tick Shop
boundary. The real Chengdu proof earns14 complete canonical/Recovery checkpoints
per process, both Field and Farm closures, full-price repurchases, atomic
Field3 refusal and256 exact continuation ticks without injected state.

The unchanged Rule41 A–E proof separately passes23 checkpoints and two20400-tick
continuations. All23 canonical saves remain literal-equal to Prompt06; audit SHA:
`b8fb99bc0e7fb6c838515045a1600ac94d8ace5e8364d51cb26b8e5c566f4203`.
Its−6270 Funds are debt, not economic stability or the later mixed-city proof.
Fresh core parity passes74/74 with117 current bindings and literal historical
numerical results; the evidence contract passes1/1. Published report SHA:
`fcf86da0161413308a706237dc1602afd9f04707baa614007f1724cea92a2fb8`.
Matching historical binaries/libraries preserve62 canonical profile1–10 cases
and246 Rules24–35 artifacts, including137 paid artifacts; all guards pass.

Earlier failed runs remain retained:01's private-API test compile error;
02's synthetic source-policy/terrain, Farm-pause and RuleGate expectations;
03's missing wheel coordinates; and04/05's impossible preview expectation for
the correctly disabled lifetime2/2 tool. Test corrections preserve strict
source admission, World capacity/refusal and state neutrality. The corrected
single-View06 pass and final complete07 pass are separate receipts.

Two actual Cocoa/Metal/system-SDL3.4.14 probes use executable SHA
`a057220c3fb902b5d8293b9459ddbc97782d8931e9f15ba50f3fc44ee79c66d6`.
Farm21 shows closed Field22 (work80/picked1/returned1) separately from new
Field23 (work81/picked1/returned0, cargo1 at2621). Ordinary steps earn its source
return at2625; F9 restores paused2622 with loaded Field23 and old Receipt22.
Full F5/F9 bytes match SHA
`05b602e09e6b84f591117075aa5dba01f1c3d41c6bcd53b29d8f78c0db166d27`.
Normal1×/2×/4×, F1, Help and the lifetime2/2 reason are visible. A separate
menu6 / Normal / Chengdu / Empty start has tick0,12000 Funds, zero residents,
bodies and origins; F5 / step1 / F9 restores that exact empty state. Both own
apps are closed;83/67 retained events have zero overwrites and all helper /
source / Original / save / bundle guards pass. No09 native mouse test was
attempted: it remains NOT_VERIFIED after08's reproducible input-bridge failure.
Human and distribution acceptance remain NOT_RUN; these results establish no
universal Original parity or later mixed-city acceptance.

Evidence remains private under `.local/agri-human-20261203/run-01/` and
`.local/agri-mac17/`. With an existing configured build in `BUILD_DIR`, its
`OPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT` pointing to your licensed installation,
and the same absolute installation path in `DATA_ROOT`, reproduce the registered
Hemp checks or the separate paid proof below. Choose new output paths for every
run. The source case skips77 only when its required model/map is missing;
the recorded run has zero skips.

```sh
ctest --test-dir "$BUILD_DIR" --output-on-failure \
  -R '^hemp-reconfiguration-(world-|save-|view$|cli$|paid-city-real$)'
"$BUILD_DIR/openemperor-advanced-food-logistics-acceptance" \
  --data "$DATA_ROOT" --map Cities/Chengdu.map --hemp-proof \
  --output "$PWD/.local/agri-mac17/hemp-creator-fresh"
"$BUILD_DIR/openemperor-advanced-food-logistics-acceptance" \
  --data "$DATA_ROOT" --map Cities/Chengdu.map --hemp-proof \
  --output "$PWD/.local/agri-mac17/hemp-replay-fresh" \
  --replay "$PWD/.local/agri-mac17/hemp-creator-fresh"
```

## Fire warning and paid bootstrap (Prompt10)

Rule42's normal header, Income/start plan and House/producer/Watch Inspectors
now separate actual risk, fire, protection and incoming service. ETA uses the
completed World tick and the usable saved path; a returning Inspector's ETA
is to its Watch, not another protection grant. Paused jobs retain fire risk
and installed upkeep. No World rule, schema, price, dispatch, risk or timer
constant changes; historical41/classic guidance remains separate.

The final arm64 Release run `checks-p10-02` passes24/24 in27.60 seconds,
including four Guidance cases, four World cases, ordinary View controls,
supplied-source Creator/Replay and historical Fire/Save/View/core-contract
checks. Receipt SHA:
`f95533cd45cc03e11439a9d648be78ebd3e6284e42e24d3f1b128eecbbaba2c0`.
Cases cover completed ticks0/19/20/1999/2000/2600, no-Watch early warning,
unstaffed/paused/disconnected/burning Watches, real outward/returning visits,
actual extinguishing versus natural expiry, exact58 F5/F9/Recovery and pure
frames. Normal source/target/Inspector links, stale-leg cancellation, scroll,
focus, real resize and1×/2×/4× preserve paid state and selected clock/speed.

The predeclared Normal/Chengdu criteria are saved before measured ticks:
maximum12000, observation through at least2600, all ten fixed core owners
visited by their original2000 deadlines, every first visit physically returned,
actual same-House Wheat consumption and nonnegative Funds. The actual Paid
and Empty recipes both finish at2600 with no fires on any paid body; all38
active jobs are staffed at320. Their observed results are:

| Start | Construction | Installed jobs / upkeep per816 | Minimum / final Funds | Last first core arrival / return |
| --- | --- | --- | --- | --- |
| Paid |1577 |99 /198 |9917 /9917 |1315 /1340 |
| Empty |778 |38 /76 |11070 /11082 |530 /560 |

Both earn88 tax; actual upkeep is594 Paid and228 Empty. Both physically return
Wheat from Farm8 at1730, reach Market7 at1800 and House1 at1850, then consume
Wheat in that same occupied House at2029. The separate no-Watch variant is
`EXPECTED_UNPROTECTED_FIRE_CONTROL`: eight real fires at2000 expire naturally
at2600, with no Inspector/protection, zero tax and204 upkeep. It is not a
protected-bootstrap success.

For this exact source, complete the following paid layout while paused, then
resume and watch actual immigration/staffing. The recorded commands preserve
the ordinary prices and full installed liabilities.

- **Paid:** use the unchanged19-body starter at origin(98,92), costing1404.
  Add Roads(101,97–100), Watches(100,97)/(111,95), and Wheat(101,103) bound to
  primary Farm8. Pause optional owners10–13 and15–19; keep the four Houses and
  primary Well5/Ancestor6/Market7/Farm8 operating. Give both Watches and Well5
  High workforce priority. Pausing optional jobs leaves99 installed jobs.
- **Empty:** buy Roads(x98–108,y96), (x101,y97–100), (x98–101,y101); four
  Houses(x98/101/104/107,y94); Well(102,97), Ancestor(104,97), Market(107,97),
  Farm(98,102), Watches(100,97)/(108,97), then Wheat(101,103) bound to that
  Farm. Give both Watches and the Well High workforce priority.

Fresh independent Creator/Replay each preserve15 full canonical/roundtrip /
Recovery checkpoints across the three variants. All15 canonical payloads also
remain byte-equal to the retained first C++ run. Evidence is under
`.local/agri-mac17/ctest-fire-bootstrap-51677022956743e08cb0ab03e0de697d/`.
The initial `checks-p10-01` remains FAIL23/24: its Python audit expected objects
where the actual inherited fire journal uses arrival3/trip9 arrays. The strict
current-format decoder and warning-only casts/names/braces were corrected;
criteria, limits, admission and constants stayed unchanged. The117 current
core bindings remain; the fresh74/74 measurement belongs to Prompt09, not10.
This2600-tick bootstrap establishes neither universal coverage nor economic
stability. The separate20400-tick mixed-city acceptance belongs to Prompt11.

Two actual Cocoa/Metal/system-SDL3.4.14 probes use executable SHA
`82754064d74d04c43e7b268c2ea62f74c813732a41f80f9e868034ac2efb2af6`.
No-Watch1900 displays risk95 and deadline2000;100 ordinary steps produce eight
real fires with600 ticks remaining and zero protection. F5 / step2001 / F9
restores the complete actual2000 payload, SHA
`e263131a5a6704336b766d4b2a911dbcd6176436c853054018c79fa80fbd5a8a`.
The second probe shows actual Inspector20 from Watch21 to paused Hemp13 at121:
19 remaining edges, progress1, ETA215/94 ticks and protection NONE. Exactly94
ordinary steps reach its real arrival and2400 protection; F9 restores paused121
with full bytes equal to the C++ checkpoint, SHA
`e0ed73be0fbf0f89f43a1c79961b2b6b1fcb936609f5b4f02d8c6d7765629f7f`.
Actual resize1100×700→5055×1378→1100×700, three zooms and normal T show active38 /
installed99 / assigned8. Both own apps are closed;231/251 records have zero
overwrites and all guards pass. Native receipt SHA:
`7564c526ada035c56a55c005089148fb6627596773da70ddc1884e542af2c04e`.
No native mouse test was attempted; status remains NOT_VERIFIED after the
recorded input-bridge failure. Human and distribution acceptance remain NOT_RUN.

Use the configured `BUILD_DIR` and licensed `DATA_ROOT` described above, with
new output paths for every run:

```sh
ctest --test-dir "$BUILD_DIR" --output-on-failure \
  -R '^fire-bootstrap-(guidance-|world-|view$|paid-replay$)'
"$BUILD_DIR/openemperor-advanced-food-logistics-acceptance" \
  --data "$DATA_ROOT" --map Cities/Chengdu.map --bootstrap-proof \
  --output "$PWD/.local/agri-mac17/fire-bootstrap-creator-fresh"
"$BUILD_DIR/openemperor-advanced-food-logistics-acceptance" \
  --data "$DATA_ROOT" --map Cities/Chengdu.map --bootstrap-proof \
  --output "$PWD/.local/agri-mac17/fire-bootstrap-replay-fresh" \
  --replay "$PWD/.local/agri-mac17/fire-bootstrap-creator-fresh"
```

## Advanced Food logistics (AGRI-MAC17)

Explicit **Rule41/policy3/schema57**, marker
`authored-advanced-food-logistics-v1`, revision1, extends Rule40 through the
existing physical Food couriers and sole twelve-column account. Regular **7** /
`--advanced-food-logistics` selects it. The
[routing contract](original-economy/agriculture.md#advanced-food-logistics-agri-mac17)
defines Warehouse policies, Shop-to-parent-Market meals, current-row quality,
deadline/cursor selection and unchanged capacities. Rules1–40/schemas1–56,
default selections, Salt/Spices and their recipe balances remain exact.

### Focused development evidence

The matching assertion-enabled native Debug build passes **46/46** focused
checks (`.local/agri-mac17/dev-focused-08.xml`,13.14 seconds):37 independent
World cases, five Save/Recovery cases, SDL View, CLI, acceptance CLI and Help.
Each raw kind and meal grade has positive relay/direct consumption coverage.
The Warehouse32 case earns all stock through paid production and real recipes;
the staffing case loses and reacquires actual workers without injected state.
Further real cases fill House8, reserve two distinct loaded Warehouse sources
for the same House without exceeding raw4/total8, refuse current/begun Road
removal atomically, and reject a loaded Shop→Market meal at the paused target
before its one-time physical source return, repair and actual House consumption.
Hostile saves cover unpaid targets, premature dispatch/input/arrival clocks,
forged first receipts, duplicate/orphan cargo, capacities, source reservations,
wrong generations and atomic failed publication. A loaded policy change keeps
its original journey. A closed target or road cut retains real cargo and return
room. Inspector frames retain zero route preparation and World mutation.

Retained failures are evidence of development, not passing runs: focused02
exposed a missing Warehouse role in retained House quality validation; focused05
exposed a Grade1/full-storage fixture that had left the Mill's default Grade2
recipe selected. Actual01 found a report audit using a nonexistent dispatch
field and treating an empty physical return as returned cargo; actual02 found
an unjustified nonnegative-Funds assertion. Their outputs remain under
`.local/agri-mac17/`. Corrections preserve real gameplay, signed finance,
physical causality and the original deadlines.

The paid mixed-city report records Funds and staffing rather than assuming
economic success. Its observed paid-empty/mature/final Funds are
**9389 / −1926 / −6270**. Whole-run and post-maturity minima are both−6270;
the inherited installed upkeep can incur signed debt. This city establishes
no financial stability. The catalog has **nine plant kinds plus Fish and Meat**,
eleven production origins; there are no two additional plant kinds.

The complete paid development acceptance passes independently in Creator and
Replay (`.local/agri-mac17/dev-actual-03.xml` and
`.local/agri-mac17/ctest-paid-city-de8163b8211c47019b2b6a77f6587d3d/`).
Each process checks23 complete canonical Save/Load documents and publishes23
real Recovery event checkpoints with fresh restoration at publication. Normal
Recovery retains only its start and latest five checkpoints. The QA report's
`checkpoint_limit=32` bounds selected QA events, not Recovery retention.
All A–E chains have accepted arrivals and later House consumption: raw
Farm→Warehouse1→Warehouse2→Market, direct Warehouse→House, Shop→Market meals
grades1–5, genuine Salt/Spices Grade5 and inherited direct Shop→House.
All12 Food kinds are actually consumed. Five Food crop returns, Hemp receipt,
three plantation returns and actual Fish/Meat unloads establish eleven positive
production origins; this does not claim House use of every material product.
The43-body/46-channel city matures at tick25485 and continues exactly20400 ticks
to45885. Final actual workforce is212 used/212 active required from291 residents.
A real occupied-House missed demand at397 precedes actual delivery at2944 and
sole consumption at3304; staged Market pause is part of this recovery evidence,
not a universal steady-state guarantee. Creator/Replay canonical bytes, observed
Funds/workforce/shortage counters and protected supplied-source bytes match.

The matching full Alpha runs independently reproduce that acceptance in all
three configurations. Read-only cross-configuration audit confirms all23 manual
and23 roundtrip documents per Creator/Replay across six runs are whole-byte
equal:138 manual and138 roundtrip payloads. All138 Recovery publications have
matching canonical hashes/metadata; the30 retained latest payloads and six starts
also compare as full bytes. Normal five-checkpoint rotation is preserved.

| Configuration | Actual paid Creator/Replay root under `.local/agri-mac17/` |
| --- | --- |
| Debug |`ctest-paid-city-f63abc3a9eef47fdbe7c06dd2b57e1ce/` |
| Release |`ctest-paid-city-962d528f4fe8414e906acf6960f477ba/` |
| ASan/UBSan |`ctest-paid-city-5047268133e84d8ba6d519075eaefbcf/` |

Each final House consumption vector in raw7/meal5 order is
`[62,59,56,19,41,176,26,56,14,13,24,9]`. No broader material-product House-use,
universal fairness/retention or financial-stability claim follows.
Receipt `.local/agri-mac17/final-01/actual-alpha-cross-configuration-01.json`,
SHA256 `676c3c8e993436ca8ce20da8c760cda2f2016b742175a9c7da95283dfc47ce8b`.

The cold Alpha01 candidate is frozen at953 technical files, manifest
`.local/agri-mac17/final-01/frozen-source.json`, SHA256
`8ffe5a6e134b09b33ed9523bf2dbe6cdf4cea3cede796201ba09550bbf0cc269`.
Its529 registered cases retain all483 predecessor cases and exact deadlines,
scheduling/skip/failure properties. The private native toolchain SHA256 is
`e56108247ec3e5f29e9f667fa715982e831e7ec1dafa3383bd954e97d488cb43`;
Debug and sanitizer retain assertions with `-g1 -O1`, Release uses its ordinary
optimization. Recorded cold command (use fresh suffixes when repeating):

```sh
CMAKE_GENERATOR=Ninja \
CMAKE_TOOLCHAIN_FILE="$PWD/.local/agri-mac17/native-validation.cmake" \
python3 tools/alpha_check.py --system-sdl --jobs 8 \
  --data .local/gog-extracted/app \
  --build-dir .local/agri-mac17/alpha01-debug \
  --release-build-dir .local/agri-mac17/alpha01-release \
  --sanitize-build-dir .local/agri-mac17/alpha01-sanitize \
  --report .local/agri-mac17/alpha-final-01.json
```

The complete cold Alpha01 matrix is **PASS**:

| Stage | Actual result |
| --- | --- |
| Debug |529/529 PASS;0 skipped;2172.832s |
| Release |529/529 PASS;0 skipped;1798.541s |
| ASan/UBSan |529/529 PASS;0 skipped;12460.591s |
| Historical-profile endurance |PASS:100000 ticks and12 real JSON roundtrips per configuration |
| Render stress / session lifecycles |PASS:3000 frames each Debug/San,100 sessions,owned texture counters zero |
| Read-only supplied inputs |PASS:all9 used files unchanged;configured Original acceptance |
| Full inventory and frozen source |PASS:all529 unique registered cases ran in each build;953 technical files retain exact bytes/modes |

The full report is `.local/agri-mac17/alpha-final-01.json`, SHA256
`dc4bc2e39071a81771e4968feca8499952556e8cec5589c7052215b6e27c7217`.
Root independently checked every actual JUnit/inventory and the frozen tree in
`.local/agri-mac17/final-01/root-matrix-verification-01.json`.
Release executable `.local/agri-mac17/alpha01-release/openemperor` has SHA256
`1e46f3034807d859491d536634621f00da908154c639d669cf614ab71f0c6b67`.
These builds record base `6e91f704fb252bc031bc379d3041513c9f0b8098` plus
the frozen working tree; publication does not claim a later rebuild.
On macOS LeakSanitizer is disabled because the Apple runtime does not support
that mode; ASan/UBSan and project-owned resource counters remain enabled.

Automated mouse acceptance, the user's unassisted Human Playtest and distribution
acceptance remain **NOT_RUN**. See the
[human checklist](../HUMAN_PLAYTEST.md#advanced-food-logistics--rule41--policy3--schema57).

The independent Debug core preflight passes **74/74** with46 parity,
18 corrected-bug,6 unverified and4 unsupported classifications. Its portable
public report changes only current source fingerprints108→110; every numerical
case, vector, observation and other public field remains literal-equal.
The30 parity contract controls also pass. These additive World/API fingerprints
require matching fresh archives and establish no Original logistics parity.
Matching final Debug/Release/Sanitizer comparisons now each pass **74/74**;
their complete portable reports equal the maintained public evidence. All
frozen sources, Alpha receipts and linked-library guards remain unchanged.
Receipts are `.local/agri-mac17/core-alpha01-{debug,release,sanitize}-01/`
and the adjacent `*-verification.json` files. Historical complete-document and
paid replay comparisons also pass in matching Debug:
246 artifacts/137 paid saves from Rules24–35, plus the unchanged Rule36
24000-tick plan/trace,20 checkpoints,40 complete canonical/roundtrip files and
six actual Recovery payloads. Frozen source, Original/model inputs, prior
archives/baselines and matching libraries remain unchanged. The private
historical receipt is `.local/agri-mac17/historical-debug-01/verification.json`.
The recent Rule39/schema55 and Rule40/schema56 comparisons also pass:
47 complete canonical and47 complete roundtrip payloads remain literal-equal
to the protected prior Creator bytes, with47 real Recovery events validated at
publication. Rule39 covers nine paid empty/settled owner lifecycles and64-tick
restored continuations; it adds no active-cargo claim. Rule40 covers both genuine
Grade5 recipes, loaded Salt/Spices and meal legs and the full12000-tick
continuation. Actual Recovery rotation remains five checkpoints; the QA event
selection bound is32. Both current children exit0 and the prepared159-file prior
baseline seal, complete sources, Alpha/toolchain and libraries remain unchanged.
Receipt: `.local/agri-mac17/recent-historical-alpha01-01/verification.json`.
The final aggregate is
`.local/agri-mac17/final-01/independent-core-historical-agent.json`, SHA256
`2c65576b1ac9cf362949d16c279bb23edd5ca52a5fc54faffd6b313a1ef2248d`.

### Native Cocoa/Metal observation, 2026-12-01

The isolated diagnostic session is
`.local/agri-mac17/native-01/session-01/`. Its three own apps use the exact
Release binary above and17 official public compatibility JSONs,20 regular files
per bundle. No Original assets are bundled. Actual diagnostics report **Cocoa /
Metal / SDL3.4.14**, logical/window/framebuffer1100×700 and backing density1.0;
this is not a Retina2 test. General settings remain CityV11. Regular menu7,
Normal/Chengdu/Empty city starts exact41/3/57 at tick0 with12000 Funds, zero
residents and zero paid bodies. F5 writes its own exact57 target. Controls Help
and Food-processing Help were opened; this does not assert all13 native pages.

Both loaded seeds are genuine retained Release acceptance checkpoints.
Warehouse27→26 carries one Wheat portion on counted channel18 at tick1956,
begun edge1. Initial F5 equals the source's full326230 bytes. A real paused step
and F5 establish tick1957/edge2; a further unsaved step visibly reaches1958.
F9 and F5 restore the entire tick1957 payload, SHA256
`9e481b429d02c766c61fae5082654693b6db526def3f1fd6cb313fffae7a0e82`.
Market11→House7 carries four actual Grade5 meals on channel4 at21684/edge1.
Initial F5 equals its full595189 source bytes. The same real sequence reaches
saved21685/edge2, unsaved21686 and exact restored21685, SHA256
`594875195723f350a4d9858458c77ce47cd33b449ddebf171ef98b206bdfae94`.

Keyboard selection exposes the actual Warehouse relay and FoodShop inspectors.
Source stock can be empty while genuine courier cargo is owned in transit.
Top-level route/status/staff text was observed; all scrolled twelve-column rows
and native pointer picking remain outside this smoke. Qualified static Warehouse,
House and road art appears alongside labelled authored Mill/FoodShop/SaltMine
fallback. Original animation parity is not established.

Camera1×/2×/4× was visibly captured for both loaded contexts with unchanged full
paused save bytes. The first CUA `z` attempt maps to application Y on this native
keyboard layout and selects an unplaced tool; it did not zoom or place a body.
That attempt is preserved and excluded from zoom evidence. Corrected CUA `y`
delivers application Z and records1→2→4→1. Four ordinary launches quit normally;
F1's initial diagnostics toggle was closed, and actual Help used H.
The preservation verifier passes for the complete953-file source, Alpha,
Original tree, supplied paid inputs, prior native evidence, own bundles and linked
libraries. Private preparation SHA256 is
`14e471ad44cc19db76fd3da6fc456914b16b86060a6b74468551e8c25ce89a08`.
Raw-event/independent audit receipts accompany the root observations in that
session. The four raw streams contain150 events/150 retained records, zero
overwritten and no mouse-button/wheel/motion records. Global SDL Quit correctly
has window_id0 while its observed app window remains2. Captures contain actual
JPEG bytes at1100×732 including the32px titlebar, despite the preserved `.png`
filenames; no image conversion or invented DPI result is claimed.
Native mouse automation, human play and distribution remain **NOT_RUN**.
Independent native audit:
`.local/agri-mac17/native-01/session-01/independent-native-audit-01.json`,
**SCOPED_PASS**, SHA256
`17fc181457eb0254e08c12eb0e150ae4dbe6b23bdfb1726087c28fe655a9e98a`.

## Salt, Spices and grade5 meals (AGRI-MAC16)

Explicit Rule40/policy3/schema56, marker `authored-salt-spices-grade5-v1`,
revision1, adds paid finite Salt Mines, prepaid physical Spices imports and
Grade5 Dinners28. Regular **0** / `--salt-spices-grade5` selects it. The
[Agriculture contract](original-economy/agriculture.md#salt-spices-and-grade5-meals-agri-mac16)
defines the authored quantities, timing, limits and controls. Rules1–39,
schemas1–55, defaults and the shared82-body/58-channel budgets remain exact.
The supplied model's price/staffing and observed recipe branches do not prove
Original mining, trade, footprint, unit conversion, timing or artwork parity.

### Cold Alpha03 and matching independent proofs

The frozen944-file source manifest is
`.local/agri-mac16/final-03/frozen-source-02.json`, SHA
`42d41d18398bbf6193c4b790b03f6d4a0743470234e8862a5bfb4e3d82086b27`.
Tests ran against merged base `2090ee6436d1bac31f5da5fa1d41f18600dbde9c`
plus the reviewed working tree. Publication of those same sources does not
claim a later rebuild. All three builds are fresh native arm64 builds; the
private toolchain SHA is
`e026ba05a441b45c8c4a2a5324e8914f91addd5e9d248c249550ce908a0eec70`.
It uses assertion-enabled `-g1 -O1` in Debug/Sanitizer and normal Release
`-O3 -DNDEBUG`, system SDL3 and isolated output roots. Recorded command; choose
new destination suffixes when rerunning:

```sh
CMAKE_GENERATOR=Ninja \
CMAKE_TOOLCHAIN_FILE="$PWD/.local/agri-mac16/native-validation.cmake" \
python3 tools/alpha_check.py --system-sdl --jobs 8 \
  --data .local/gog-extracted/app \
  --build-dir .local/agri-mac16/alpha03-debug \
  --release-build-dir .local/agri-mac16/alpha03-release \
  --sanitize-build-dir .local/agri-mac16/alpha03-sanitize \
  --report .local/agri-mac16/alpha-final-03.json
```

The complete cold Alpha03 matrix is **PASS**:

| Stage | Actual result |
| --- | --- |
| Debug | 483/483 PASS;0 skipped;2128.406s |
| Release | 483/483 PASS;0 skipped;1702.178s |
| ASan/UBSan | 483/483 PASS;0 skipped;11869.691s |
| Historical-profile endurance | PASS:100000 ticks and12 real JSON roundtrips per configuration |
| Render stress / session lifecycles | PASS:3000 frames each Debug/San,100 sessions,owned texture counters zero |
| Read-only Original inputs | PASS:all9 used files unchanged |
| Complete pipeline | PASS;18540.446s wall time |

The report is `.local/agri-mac16/alpha-final-03.json`, SHA
`f7754fbd6029b573a02b7efa32d9dfd72523d4153e40fcd207cf3caee2bfc306`.
Root's independent inventory/JUnit/source check is
`final-03/root-matrix-verification-01.json`, SHA
`98f9cb728663a8ad457d10977f9c873f90c42ae1fbb74074f16370740b50f6bf`,
under the same private root. `full_data` names the runner's configured data,
adapter and rendering scope; it does not establish Original gameplay parity.

There are25 MAC16 registrations:20 disjoint World scenarios, Save, View, two CLI
contracts and actual paid-city acceptance. Every inherited458 registration,
command, timeout and scheduling property stays exact. The20 selectors retain
all assertions and the same600-second individual deadline; they separate the
previous monolithic executable's independent scenarios. The low-Funds fixture
pays for4963 real roads through existing bounded World road batches, without
granting funds, stock, population, staffing or ticks. It retains the exact
atomic prepaid-import refusal:10.374s in the focused sanitizer run and
12.172s in the complete ASan/UBSan matrix.
No deadline or gameplay speed was changed.

Matching independent **Debug, Release and ASan/UBSan each PASS74/74**, with
complete portable equality to `docs/original-economy/core-parity.json`, SHA
`2fbc95a997608e2ae51906e3995a86bb0fd103995e845fad027c0fb24bd9914d`.
The46 parity /18 corrected /6 unverified /4 unsupported classifications remain
exact. The actual historical `--execute` command reproduces246 artifacts,
including137 paid saves for Rules24–35, and the separate Rule36 replay's
24000 ticks /20 checkpoints /40 canonical and roundtrip files /6 Recovery
payloads. Plan, work trace and final state match literally. Only ordinary
random Recovery filename metadata is normalized after full payload checks.
This bounded byte proof does not by itself cover every historical Rule1–39
save; the complete matrix retains their separate regressions.

The aggregate is `final-03/independent-core-historical-agent.json`, SHA
`7623f922cad74eb94063443651eb2ad1e6d9828dbee3f70ff70f1e3f8038c20f`,
under `.local/agri-mac16/`. It records all four actual sequential commands,
exit0 statuses, reports and source/library/Original/baseline/SDK guards.
Historical verification SHA is
`f8882f093d08a0cfe8e17eb798a7ad8ca02329831142e8e339d9144f5ebec5b0`.
The private decoded Rule36 creator copy remains unchanged; retained compressed
baseline inputs were not rewritten.

Alpha01 retains its failed reviewed-source/API fingerprint check and interrupted
matrix. The reviewed correction changes only public metadata fingerprints,
including `current.files`103→108; all74 cases, observations, classifications
and eleven core DTO pins stay exact. Alpha02 retains its completed464/464
Debug/Release results and the new monolithic World test's600-second sanitizer
timeout, with no sanitizer diagnostic. Its interrupted sanitizer matrix is not
a PASS. The initial split20-case sanitizer focus passed, including the slower
584-second road setup; only the genuine paid road batching then reduced that
setup to10 seconds. Failed/setup/interrupted receipts remain under ignored
`.local/agri-mac16/`; only the final matching Alpha03 is the completion matrix.

### Actual paid production, consumption and replay

The registered supplied-source Chengdu scenario passes in all three
configurations. Its123 paid commands construct26 bodies/27 channels. RecipeA
(four distinct raw plus Spices) completes at7080; actual House consumption
follows at7384. RecipeB (three raw plus Salt and Spices) completes at12502;
both alternatives have actual House use by12637. A further12000 ticks reaches
24637, with20 Grade5 portions consumed through the sole House Food event.
No injected stock, funds, residents, staffing or arrival flags are used.

Each of two independent processes verifies11 full canonical and Recovery
checkpoints, including prepaid outbound, loaded caravan, active Grade5 work,
loaded Mill→Shop and Shop→House cargo, both recipes and actual consumption.
The final sanitizer result is
`.local/agri-mac16/ctest-paid-city-64165b8bfa1c496398d173deed5abe8b/result.json`,
SHA `26fa5345f41d6d0c401cad72ea637ee7f71934758713a5e7f409c6ac8eeaf5fe`.
Original inputs and executable guards remain unchanged. The older focused
`ctest-paid-city-57343933a75a4d3cadd2d5afc4069594` supplies the native smoke's
earned inputs and predates the coincident-two-Mine receipt correction; it is
not substituted for the final matrix's paid acceptance.

### Bounded native Cocoa/Metal keyboard and F5/F9

Native02 is **PASS_BOUNDED_KEYBOARD_SMOKE**. Three isolated apps contain only
our executable, launcher, plist and17 public compatibility JSONs; Original
data and earned saves remain external. Actual Cocoa/Metal reports1100×700
points/2200×1400 pixels, density2, no stderr and normal SDL quit. Menu0 starts
an empty40/3/56 city and F5 saves normally. An earned active Grade5 save
reproduces the full saved state at tick6981; one real tick/F5 earns6982/work2,
then an
unsaved6983 and F9/F5 restore the full saved baseline at tick6982. The real loaded Spices
caravan similarly preserves cargo2/reserved2 across395→396→unsaved397→396.

The observation receipt is
`.local/agri-mac16/native-02/session-01/native-observations.json`, SHA
`0f613a38ba2922fe133851d415c588fd72fea5d288f77a72512d4691dcb855ef`.
The independent audit SHA is
`ae4a50c3d6b49b00f3f43e6ee4bf322441106a2f50d30f5fe8487641ae6a55e8`.
It accounts for174 raw events through102 retained records, with zero
overwrites. Seventy-seven mouse motions coalesce into five retained records;
each retained record has unchanged state and no action. Those records do not
individually retain all intermediate motion states, and the motion source is
unattributed. No native pointer construction is claimed.

The post-Alpha scoped binding is
`.local/agri-mac16/native-03/final-binding-02-post-alpha.json`, SHA
`a662153cc5269283a2f0c606e24510e7ee858b7c71f0832363a859d3196b0d6f`.
It verifies all374 runtime/header/resource files, compiler/flags/SDL, the
completed Alpha03 report and all Native02/Original/earned-Recovery/prior-native
guards. The entire final Alpha03 Release executable and native bundle copies
are byte-identical, SHA
`13761388eb70416929f20d1364bdcedcf8eb5cb3885ae51978eebe012385d5d2`.
Only the reviewed CMake/World-test delta separates this freeze from Native02's
source preparation. This is no new GUI run or whole-static-archive equivalence
claim; the earlier stricter archive-mismatch refusal remains preserved.

Native acceptance covers keyboard setup, inspection and persistence of already
earned saves; it does not establish native mouse placement, a human-played
production chain or Original runtime parity. Mouse automation, human playtest
and distribution-package acceptance remain **NOT_RUN**.


## Build and automated checks

From the repository root, with the dependencies described in the
[build guide](../README.md):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

For the complete macOS arm64 validation pipeline:

```sh
python3 tools/alpha_check.py --system-sdl --jobs 2
# Include the optional read-only original-data check and package validation:
python3 tools/alpha_check.py --system-sdl --jobs 2 --package --data /path/to/emperor
```

The default build directories are `build/`, `build-alpha-release/` and
`build-sanitize/`. Build, report and package destinations must be new paths;
existing outputs are preserved. Select isolated paths with `--build-dir`,
`--release-build-dir`, `--sanitize-build-dir`, `--report`,
`--package-build-dir` and `--package-dist-dir`. See the
[packaging guide](macos-packaging.md#alpha-acceptance) for a complete command.
The default report is `.local/reports/alpha-check.json`. The runner records the
actual registered-test inventory and JUnit results. It runs the registered tests,
100,000-tick deterministic endurance with real JSON roundtrips, render stress
and repeated menu/session lifecycles. The optional data check verifies the
original files it actually uses remain unchanged. On macOS LeakSanitizer is
disabled; project-owned texture counters provide a separate lifetime check.

Feature-specific original-data checks are additional evidence. Use the runner
documented with the affected feature, for example
[Ramps](city-v16-ramps.md), [Bridges](city-v16-bridges.md),
[Service coverage](city-v16-service-coverage.md) or
[joined ramp rendering](rendering/multi-ramp-integration.md). A finite scripted
scenario does not prove every layout, long-play outcome or original-game parity.

## Complete Agriculture reconfiguration (AGRI-MAC15)

The explicit successor is **Rule39/policy3/schema55**, marker
`authored-complete-agriculture-reconfiguration-v1`, revision1, regular **9** /
`--complete-agriculture-reconfiguration`. It inherits38, preserves the sole Food/Goods/Aux accounts, all
historical save generations and normal defaults. Paid Farm, plantation sheds, Quay, Tent, Mill, FoodShop
and Warehouse owners may retire only after their actual work, children, stock and physical returns
settle. See the [owner lifecycle and
limits](original-economy/agriculture.md#complete-agriculture-reconfiguration-agri-mac15).

The World suite earns partial/loaded Grower, material, Boat, Hunter, recipe and delivery states before
Drain/removal; it covers incoming reservations, road cuts and repair/seasonal expiry, natural fire,
closed upkeep, child-first provenance, all nine empty owner types, paid/new-ID rebuilds, journal
capacity and hostile post-Drain allocations. Save tests cover before/during/loaded/settled/closed/
rebuilt states, paired continuation, real Recovery payloads, atomic hostile refusal and exact
schema54/55 separation. Scripted SDL covers the600×400 regular and retained menus, key9, Help,
confirmation/cancellation, paid owner removal/ rebuild and F5/F9. It does not establish human mouse
acceptance.

Actual-data acceptance has two scopes. The nine-owner companion uses nine separate admitted Worlds with
zero earned stock/work, four canonical/manual/ Recovery checkpoints, same-footprint paid rebuilds and64
restored continuation ticks; two processes must produce identical saves. The independent launcher checks
each actual Recovery manifest, file, tick/sequence, full payload and SHA before normalizing only its
random filename nonce. The mixed-city successor uses the existing235-command,65-body/58-channel plan and
unchanged14 criteria, physical production/consumption, independent replay and Recovery comparisons. It
does not prove owner reconstruction in a city already at58 lifetime channels. Historical
`restoredSliceV1` remains **PARTIAL** with nine failed criteria and exact diagnosis/replay. The separate
fresh Rule39 `freshV2` city earns all14 criteria through120000 ticks.

The explicit Rule39/schema55 capacity policy, revision1, retains **eight** pending/closed journal
entries, **82** paid body biographies, **58** lifetime channels and every per-kind quota; historical
Rules1–38 retain their policies. Full-price/new-ID rebuilding requires remaining capacity. Eight closed
Fields can fill the journal before their Farm closes: removal then atomically refuses `HistoryCapacity`.
No slot reclamation, refund or limit increase occurs. Raw Mill ingredients must be processed before
Drain; they have no reverse route. Pause/fire, road cuts or full/unsupported receivers can retain actual
stock and cargo indefinitely with a refusal reason; cancellation cannot discard them.

### Cold Alpha04 matrix and independent checks

The current934-file freeze is `.local/agri-mac15/final-04/frozen-source.json`, SHA
`53ec763a629c4b2801dabe51e0317e0d958b3d07178d025b7e3229de4129b7dd`. The complete cold Alpha04 matrix is
**PASS**. All934 source bytes/modes, the toolchain, complete case selection and individual deadlines
remain exact.

| Alpha04 stage | Actual result |
| --- | --- |
| Debug registered cases | 458/458 PASS;0 skipped;2069.451s |
| Release registered cases | 458/458 PASS;0 skipped;1666.898s |
| ASan/UBSan registered cases | 458/458 PASS;0 skipped;11658.035s |
| Historical-profile endurance | PASS:100,000 ticks and12 full JSON roundtrips in each configuration |
| Render stress and session lifecycles | PASS:3000 frames in Debug/San,100 sessions;owned texture counters zero |
| Read-only Original inputs and final source guards | PASS:9 used files unchanged;934 source paths/toolchain exact |
| Complete matrix | PASS;17960.725s wall time |

The report is `.local/agri-mac15/alpha-final-04.json`, SHA
`7e434b1b3e6966c2dee0aeae35b94664dce0cc20932d171077220318fb24c339`; `final-04/verification.json` under
the same private root has SHA `6f2e8fe0245bb4a72e3d3b5ccd2528fe738b2502f5b3d03e19916a3d46033c71`. The
runner's `full_data` scope covers its configured file/adapter/render checks; it does not establish
Original-gameplay parity.

Recorded cold native arm64 command; choose fresh destination suffixes to rerun:

```sh
CMAKE_GENERATOR=Ninja \
CMAKE_TOOLCHAIN_FILE="$PWD/.local/agri-mac15/native-validation.cmake" \
python3 tools/alpha_check.py --system-sdl --jobs 8 \
  --data .local/gog-extracted/app \
  --build-dir .local/agri-mac15/alpha04-debug \
  --release-build-dir .local/agri-mac15/alpha04-release \
  --sanitize-build-dir .local/agri-mac15/alpha04-sanitize \
  --report .local/agri-mac15/alpha-final-04.json
```

The isolated Ninja toolchain uses assertion-enabled `-g1 -O1` for Debug and sanitizer, normal Release
`-O3 -DNDEBUG`, native arm64 dependencies/deployment and separate visual outputs. Its SHA is
`cbc62d119e0aac1a6936b06b595cdc33ccdbe06d3b138fb1caedb5fa22b62392`; all cases and individual deadlines
remain unchanged, with no build reuse.

Matching independent **Debug, Release and ASan/UBSan each PASS74/74**, with complete portable equality
to `docs/original-economy/core-parity.json`, SHA
`6180a7a7cd093a21c65ce8be4098f99e348ee379ceb183c6645800cb5edcdbbf`; 46 parity /18 corrected /6
unverified /4 unsupported classifications stay exact. `historical-debug-05` reproduces **246 artifacts
/137 paid saves** for Rules24–35 and Rule36's **24,000 ticks /20 checkpoints /40 canonical and roundtrip
files / 6 Recovery payloads**, with literal plan/trace/final equality. Only ordinary random Recovery
filename metadata is normalized after payload verification. All source/library/baseline/Original-input
guards are unchanged. The aggregate `.local/agri-mac15/final-04/independent-core-historical-agent.json`,
SHA `5c096e465c5f8e31117ad75d7402403943316824f10e7dc7eb96017cae64f94c`, records actual commands,
including historical `--execute`, and all report hashes.

Prior01/02/03 failed or interrupted attempts retain actual reports/logs/guards privately under
`.local/agri-mac15/`:01 stopped during compilation with unsuitable full-debug defaults;02 stopped before
matrix tests at an omitted39 QA selector; 03 completed builds, then its Debug QA gate still expected
Rule39/policy0 and was deliberately stopped after451 recorded results before the assertion fix. Only QA
selectors/assertions changed; production, cases and deadlines did not. Earlier historical
preflights/setup failures retain their own statuses. None is relabelled as a completed matrix PASS or as
the current matching evidence.

### Bounded native keyboard, Help and persistence smoke

The actual macOS smoke is **PASS_BOUNDED_KEYBOARD_SMOKE**, using the retained
`alpha02-release/openemperor`, SHA `0f500dc7974717afa6832c3ab7734cf84d9ab68c572cc49e076fb743263234a1`.
Three isolated apps contain only our executable, launcher, plist and17 official compatibility JSONs;
Original assets and earned source saves remain external and read-only. All126 input records report
actual Cocoa/Metal with no stderr. Key9 opens Rule39 setup, Empty city on Cities/Chengdu.map shows
schema55, the nine-page Help includes owner guidance, and native F5 saves normally.

The earned loaded-Grower save at tick3343 reproduces its full source bytes, SHA
`0524970e44f1a8037c1d05db14f8ad61c2fd07fab1494ee60743f4456d94d2fb`. A real period step/F5 earns3344, SHA
`8c1fc79d679f07397970bbccfaf957967dfe323dbcc48e83ad20df71a8c9a488`; unsaved3345 then F9/F5 restores
those full3344 bytes. Paused pan/zoom/Help leave that save exact. All three apps quit normally;
screenshots were inspected. The native receipt is `native-01/session-01/native-observation.json`, SHA
`ea34bd0cb1f841b3e63b6bce739f0dec7bf0dd9c1cb7acdb689ae9cc87321f91`, under `.local/agri-mac15/`. Post-QA
preservation in `native-01/post-qa04-preservation.json`, SHA
`81002083fa0f535479136d8939fad4a836ae3124544a86ebd7dc7d5b0ce064bd`, binds unchanged production, binary,
bundles, inputs/outputs and prior Native06 evidence to final04 with the explicit single QA-assertion
delta; it is no new native run or whole-matrix proof. The final seal
`native-01/final-preservation.json`, SHA
`e1c8b44458f563ace3c4f0bafaa6a3c077785b61688aaf035e69e35d593c75d4`, binds those guards to the completed
Alpha04 PASS with that expected QA delta. It is no new GUI run or standard preparation whole-source
PASS. Historical Rule38 Native06 keeps its own scope.

Native owner pointer selection remains **NOT_VERIFIED**: observed SDL button positions were `[0,0]` and
`[57.80078125,0]`, selected-building ID stayed0, and no native Drain/removal/rebuild occurred. This
establishes no coordinate fix. Scripted SDL and World lifecycle tests remain separate. Human and
distribution package acceptance remain **NOT_RUN**.

## Final Agriculture integration (AGRI-MAC14)

### Current Rule38 closure: automated and scoped native checks PASS

The current completion candidate is explicit **Rule38/policy3/schema54** on
merged base `aa58837df2dae184669cb9b096045d7b98f93923`. It adds the separately
selected `authored-quality-aware-food-dispatch-v1` contract/revision1 and retains
the inherited irrigated-harvest marker/revision1. Rules37 and older, their save
generations, normal defaults and the82-body/58-channel limits remain separate.
The implementation is committed as
`ac10fc5782ff77a559319f4df078373cc8912949`. The tested binaries were built
before that commit: their displayed revision remains base `aa58837` plus the
reviewed working-tree changes. The matching Release executable has SHA
`d0e4917afccc1456fb174a3582539d8c2045f116b48a5a6d0e78bc362c407c74`.
The post-commit binding verifies all931 technical file bytes/modes/mtimes,
the public core report and the technical worktree against that commit; it
claims no rebuild or retest. Its receipt is
`.local/agri-mac14-close/final-05/implementation-commit-binding.json`, SHA
`dc4d6197dabbaea7a502d36781fb8e51a11044b1241b9e99927cd12e7365c3a7`.
The current candidate binds931 technical source/test/resource files:
`.local/agri-mac14-close/final-05/candidate-source-v1.json`, SHA
`c86ad398521faf10be376caadbbc9af3fb66c1bfedf35f3c5e10913551a2bf23`.
Relative to frozen04, only the approved QA header described below changes;
the other930 file properties remain exact. The preceding04 candidate
`076dc6356660b195326047feb4a17a72f52a5912168254a4529c0cc5030e30fa`
followed the completed failed Alpha03 with exactly seven reviewed test-file
corrections; in that step the other924 file properties remained exact.
Production, tools, CMake, resources, test selection and deadlines are unchanged.
That earlier application receipt is `final-04/test-delta-application.json`, SHA
`3166dfd90fc447cc1229a6c2cad2626d0a6a9129e49a34179a00d91156976e5b`;
the explicit test-only approval is `boundary-tests-04/approved-test-delta.json`,
SHA `f13e978370ea1b74e8b6b719d8813352462f394bdb01d844bb7fa4f255fcb0ef`,
under `.local/agri-mac14-close/`. Root's retained exact20-path production-delta
and451-case review is
`final-03/root-source-review.json`, SHA
`72320a6dcb60a5a2c4720194c6d032532fc8dd7669643d509cd6ef3a15a53bca`,
under `.local/agri-mac14-close/`. The reviewed World API Git blob is
`23eb224d7652b5b91d7a5f8f2e276deaf61bf74f`; mechanically undoing the explicit
37/38 header additions reproduces the retained base header exactly, with the
same24 Housing API pins.

The retained03 cold core preflight passes74/74 independently in Debug, Release
and ASan/UBSan. All three portable reports are literal-equal. Compared with the
retained prior public report, only nine exact `current.files` fingerprints
change: the two new contract headers, `World.cpp`, `World.h`,
`WorldAgricultureReconfiguration.cpp`, `WorldOriginalFood.cpp`,
`WorldOriginalInfluence.cpp`, `original/OriginalModelMapping.h` under
`src/simulation/`, and `tools/original_rules_parity.py`. Cases, observations and
46 parity /18 corrected /6 unverified /4 unsupported classifications stay
unchanged. After explicit review, the actual report was published as
`docs/original-economy/core-parity.json`, SHA
`ae003c8686159a3655748c3432706a526d5f5ae52bd5212c083367f42ad2eec7`.
The prior `ca1b698d…` report and its preservation receipt remain intact.

The actual Alpha03 **FAIL** is retained at
`.local/agri-mac14-close/alpha-final-03.json`, SHA
`f2a47883f192995ed2b4ea6d30421efc406da42ed0b9092a00817f97ef96f540`.
Its three cold builds completed, then Debug ran all451 cases: **444 PASS /
7 FAIL /0 skipped**. The failed assertions were stale version boundaries in
`original-model-schema-synthetic`, `original-road-transport`,
`sandbox-city-v16-geometry`, `food-processing-world`,
`original-economy-rule-gate`, `original-deadline-inspector-world` and
`authored-land-trade-world`. Release and sanitizer suites and later Alpha stages
did not run after that failure. Its supervisor records exit1 and unchanged
source/historical/Original guards in `final-03/alpha-verification.json`, SHA
`e303edde7885741af999288e5fd74e8ce4087d917a817835fd19be595a85a09e`.
The entire attempt remains bound to its931-file freeze
`5b7ab3a91f4cdcb5542898c375a096d080bd74fd514e9a32133a4e7688d66cd2`;
no selected rerun or later correction relabels it as PASS.

The matching full Alpha04 is now a completed **FAIL**. Its retained freeze is
`.local/agri-mac14-close/final-04/frozen-source-v1.json`, SHA
`289990336aa1f481f7eea7c41e9e723b4b7910bf3b7bad36235ff09436b3b436`.
`final-04/alpha-process.json` records the actual start at
2026-11-27T03:01:35Z and Alpha PID53349. Its fresh build destinations are
`close04-debug`, `close04-release` and `close04-sanitize` under
`.local/agri-mac14-close/`. The actual report is `alpha-final-04.json`, SHA
`2286ebc7ef0f8d0631eaac2f56146a12ea46fa33867b375583e070d932e413e6`.
The reviewed command uses eight bounded jobs on the observed ten-core32GiB
host; registered serial cases and every per-case deadline remain exact.
The required inventory is the historical437 plus14 explicit additions, **451
unskipped cases per configuration**. Historical and new test timeouts are
checked exactly; no selected retry can stand in for that complete run.
All three suites completed all451 registered cases with zero skips: **Debug
451/451 PASS, Release451/451 PASS, ASan/UBSan450/451 PASS with one FAIL**.
The sole sanitizer failure is `agriculture-paid-complete-city-real`: its first
Creator exceeded the unchanged600-second child deadline. The raw failure at
`.local/agri-mac14/paid-complete-city-atu4s2h6/failure.json` records600.031s,
one timed-out Creator, preserved source inputs and the unchanged600/1800/6720s
budgets. No final whole-city report was earned by that failed process. This is
not a failed14-criterion assessment or a license to extend its deadline.

`final-04/alpha-verification.json`, SHA
`f4ec0667f1af5a9212cc82a8c22d30f6f40910651f5a6dd970da4b3d597e127c`,
records exit1 and unchanged frozen source/historical/Original guards. The
post-Alpha controller also exits **FAIL** with no stages, retaining
`final-04/root-after-alpha-01/result.json`; it started neither independent proofs
nor RSS measurement. Later general-profile/endurance/render Alpha stages did
not run after the sanitizer suite failure. Actual corepre03 and public-report
publication remain retained production evidence; no04 preflight or successful
full matrix is invented.

A reviewed05 repair changes only `tests/CompleteCityAssessment.h`:
reuse identical actual population/workforce queries within one const per-tick
observation and the same stock-owner kind within its twelve-column loop.
The delta from frozen04 header
`dffd9da6fcf93e1e4db62be4c5242ab5e5c474b6c085ac8f7b19c64de5749bb5`
to `93ae6ad86823feecc92340c3665964c4687034dcca6ed8a0661e6b71b507b206`
was applied after both actual private processes passed. The other930 source
properties remain exact. Root's actual `final-05/approved-qa-delta.json` has SHA
`f776570d1acea54fa06d0ef4585a2369c4519fa4209dbad4ce3ab16a6f3c6b8d`.
Every tick, paired full snapshot, all14 criteria, canonical output and the
original deadlines remain required.

The first private ASan cache-prototype process completes fresh0 through120000
in477.509s, within the same600s deadline. Its actual
`.local/agri-mac14/perf05-cache-sanitize-02/whole-city.json` reports all14 criteria
PASS and exactly the frozen04 Release assessment; all30 complete seed/early/
plan/boundary/final artifacts compare byte-for-byte. The second independent
private process also completes in468.379s under its own unchanged600s limit.
The actual combined `sanitize-prototype-02/verification.json`, under
`.local/agri-mac14-close/perf05/assessment-cache-01/`, is **PASS** with both full
assessments, canonical boundaries and before/after guards exact. This private
two-process proof is not full05 acceptance.

The actual cold Alpha05 is a completed **PASS**, bound to
`.local/agri-mac14-close/final-05/frozen-source-v1.json`, SHA
`78735142a4b8e290188e5715c92f1c971f1566e1ed26a5fb100313ffcab4a4fb`.
Its actual `final-05/alpha-process.json` records Alpha PID80999, supervisor
PID80862 and start2026-11-27T07:15:16.641112Z. The fresh build destinations are
`close05-debug`, `close05-release` and `close05-sanitize` under
`.local/agri-mac14-close/`. The actual `alpha-final-05.json` has SHA
`d60a3044cee8b38a8f9cc17bee583f344d7fc53a58216f6580d75b85f7478804`.
The normal unchanged Alpha CLI uses eight bounded jobs, the same451 registered
cases per configuration, serial-case declarations, compiler flags and deadlines.
Debug, Release and ASan/UBSan each complete **451/451 PASS,0 skipped**, in one
complete cold run. The supervisor records exit0, all guards unchanged and
`single_complete_full_alpha_pass=true` in `final-05/alpha-verification.json`,
SHA `26b7497a9d4a86f923f9e7e21c0561cdd87f3eb393cd8a848e28e5c6eb854340`.
Neither an existing build nor a selected retry substitutes for that result.

The same Alpha also completes100000-tick general-profile endurance with12
real JSON roundtrips per configuration,3000-frame Debug and sanitizer render
stress with zero simulation ticks/decode/uploads,100 menu/session cycles,
actual-data Industry/City-v11 checks and Release arm64 verification. Owned
texture lifetime counters close at zero. macOS LeakSanitizer remains disabled;
ASan/UBSan and those separate resource counters retain their stated scopes.
No package or installed release was produced.

The actual paid38 five-child CTest passes in280.848s Debug,229.002s Release
and1606.420s ASan/UBSan. Each earns all14 fresh0 criteria through120000,
maturity13096,106904 post-maturity ticks and ten full windows, with exact
independent creator/restore/replay and canonical/Recovery artifacts. The
sanitizer Creator and Creator-replay finish in455.580s and489.368s under their
unchanged600s child limits; all observer children retain1800s and the outer
CTest6720s. The completed old04 timeout remains a separate FAIL.

The three actual38 restored-session SliceV1 assessments remain `PARTIAL` with
new Meat0 and actual exit2, followed by exact independent replay. Their
`slice_v1_actual_diagnostic_and_replay_exact` is true. The older
`slice_v1_negative_control_and_replay_exact` flag is false for38 because that
fixed negative-control label applies only to37; it is not a failed38 replay or
a claim that38 was compared as the old negative fixture. The actual sanitizer
detail receipt retains that distinction separately from the fresh0 all14 PASS.

Root also opened all30 actual Release software-view PNGs individually, covering
ten paid visual subjects at1×/2×/4×. `final-05/release-visual-review.json`, SHA
`2756c072c530bd4e9530c1bacd73314a7c4480cbea2236b48855dfbdbb9900f9`,
binds the matching Release JUnit and source freeze. These views use historical
Rule36/policy3/schema52, retain real roof occlusion and explicitly authored art;
they establish neither native Metal nor human acceptance for38.

Actual retained03 core/publication evidence stays separate. The fresh matching05
independent proofs now **PASS**, with all before/after guards equal and the same
source freeze. Each of Debug, Release and ASan/UBSan independently reproduces
all74 cases,46 parity /18 corrected /6 unverified /4 unsupported classifications
and literal current public-report bytes. Historical Rules24–35 retain all246
artifacts/137 paid saves. The fresh Rule36 continuation preserves24000 ticks,
20 checkpoints,40 canonical/roundtrip files, six Recovery payloads, the final
save and complete work trace exactly. The combined receipt is
`final-05/independent-verification.json`, SHA
`d66b4bdeddccc539d2327636641a9dd10f2cab54cbe31e296b4153c702827ad0`.

The direct Release QA-observer measurement also **passes**: the actual compiled
observer continues the earned20000-tick seed for100000 ticks in28.142199s.
It reproduces all24 canonical/roundtrip files, initial/final states and the
entire telemetry; its report differs only in actual timing. `/usr/bin/time -l`
records122765312 bytes peak RSS, exactly117.078125MiB. The separate sampled
observer-process peak is121765888 bytes; samples can miss brief peaks. These are
measurements of the QA observer, including paired-World and persistence/audit
overhead, not GUI memory, unique physical memory or leak proof. The receipt is
`.local/agri-mac14-close/memory38-05/direct-release-01/measurement.json`, SHA
`c03d6ff38699c8e8e8b003821bf742671aba60b1f98f5f561740b58420d91460`.
Its `new_whole_wrapper_or_all14_claim` remains false: the actual Release parent
paid-city all14 result above supplies that separate acceptance.

The once-only post-Alpha controller completes **PASS**, with no retries and
unchanged input properties, in `final-05/root-after-alpha-01/result.json`, SHA
`3cbd8cb6212d7d7059c5c3b246c303f8594902099ca560a87a9dc59923277c68`.
This binds the actual Alpha, independent and RSS receipts together.

#### Scoped Rule38 native controls, artwork and persistence

Native05 and Native06 use the same matching Release executable above on
Cocoa/Metal with SDL3.4.14. Native05 observes menu8/Normal/Chengdu's paid
four-House starter:87 commands spend1404 Funds and retain10596 at tick0.
F5 writes schema54 with both the Rule38 and inherited Rule37 markers. It also
checks all nine Help pages, reverse page navigation, pan,1×/2×/4× zoom and
1100×700↔5055×1378 window resizing. That diagnostic three-file app omitted
compatibility metadata and displayed fallback art; its guarded result is
`PASS_SCOPED_NATIVE_CONTROLS_FALLBACK_ART`, not Original-art acceptance.

Native06 uses the complete17-file owned compatibility-metadata layout with
the same executable/launcher/plist:20 bundle files, no proprietary Original
payload. External Original files remain read-only. Actual opened CUA views at
1×/2×/4× show qualified Original houses, buildings and roads. Tent/Mill and
unqualified workers retain labelled authored fallback; no Original animation
or whole-scene parity is inferred. The paused loaded Rule38/policy3/schema54
city starts at tick1715. F5 reproduces its full source save exactly, SHA
`0971dcfa75fae3a54cb077e8c3b2c92ab71e048bced130b6e217e078ab4f8cd3`.
One period step followed by F5 earns tick1716, SHA
`b9328731bf5e95d209d12e9e3d78241cc07fb70d906df386680870ca04e40293`.
The next period visibly reaches unsaved1717; F9/F5 restores the entire1716
save byte-for-byte. Right-pan500ms, the1×/2×/4×/1× zoom cycle and
5055×1378↔1100×700 resizing leave the final F5 at that same1716 SHA.
The paid command sequence remains151.

Automation stopped when user interaction was detected, then resumed only
after explicit authorization. The raw405 SDL events coalesce to99 retained
records with zero overwrites; they include user pointer/wheel input and are
not automated mouse evidence. Automated pointer/picking and600×400 resizing
remain **NOT_VERIFIED** after the prior upstream `noWindowsAvailable` error.
All human and distribution-package acceptance remains **NOT_RUN**. The app
quit normally and the native app inventory was empty. Read-only Native06
verification exits0 with all931 source, Alpha451×3, archive, Original-tree,
save, prior-native and20-file bundle guards unchanged. Its final receipt is
`.local/agri-mac14-close/native-03/session-06/root-native-observation.json`, SHA
`7609de4ba0d96ad18c198d30bac02068bca887d873149d5b1f5b8e5957004fe5`,
status `PASS_SCOPED_NATIVE_ORIGINAL_ART_AND_PERSISTENCE`. Images were opened
in the CUA conversation; no retained native PNG artifact is claimed. The
historical `native-01` result below continues to cover Rule36 only.

#### Retained prototypes and provenance limits

The completed Debug prototype is narrower evidence. Its five-child paid-city
CTest passes in478.18s at the unchanged600s Creator,1800s observer and6720s
outer limits. Both fresh creators execute the same235 ordinary paid V7
commands from empty World0; the city retains65 bodies/58 channels and313
installed workers. All14 fresh-lifecycle criteria pass: actual joint maturity
is13096, followed by106904 real ticks through120000 and ten complete9792-tick
windows. Every window renews actual raw-Food, meal and all three luxury House
debits. Minimum Funds are6341, minimum edible physical reserves60, and actual
post-maturity taxes99584 cover installed upkeep82006. No actual post-maturity
devolution is accompanied by a source-row FoodQuality deficit. This finite
result does not assert uninterrupted highest-tier retention or Original parity.

The actual frozen03 Debug paid-city CTest separately passes in472.16s at
`.local/agri-mac14/paid-complete-city-5fti1q4_/result.json`. Its five children
again earn all14 fresh0 criteria, maturity13096,106904 post-maturity ticks and
ten full windows through120000, with the same6341 minimum Funds,60 minimum
edible reserve and99584/82006 tax/upkeep totals. Initial/seed/early/plan,
canonical boundaries, final state and independent process/Recovery comparisons
pass. These positive subcase results coexist with the overall Alpha03 FAIL;
they do not establish a complete03 matrix or a future04 pass.

All nine crop source kinds—five Food crops, Hemp, Tea, Lacquer and Mulberry—have
real physical source returns before maturity; Fish/Meat unloads are checked
separately. All seven raw Foods, meals and three luxuries are actually consumed
by Houses during the observed lifecycle. Meat first reaches its House debit
at1213, before the first grade4 meal debit at4120; that real early consumption
is retained when Meals later take priority. The shared assessment is constructed
before any paid command and observes every primary tick; it never imports seed
prehistory. The restored-session v1 assessment remains a supplemental result:
this Rule38 prototype reports `PARTIAL`/Meat0 there, and protected Rule37 keeps
its own `PARTIAL`/Meat0 control. Neither is relabelled as a v1 city pass.

The prototype also earns a physical harvest at3343, paid age79, from64 actual
wet growth ticks plus16 earned bonus units and five harvest-work ticks. Its
returning cargo1 remains outside Farm inventory until the real3347 receipt;
64 restored continuation ticks reproduce it exactly. Independent processes
reproduce complete initial/seed/early/plan, maturity/year-boundary and final
canonical bytes. Actual random Recovery filenames remain in reports. Before
symbolic comparison, each is bound to its real publication metadata and manual
payload SHA; a bounded whole-city publication ledger retains every metadata
snapshot, and its final snapshot equals the live history. Ordinary Recovery
rotation remains start plus the last five checkpoints. This is a QA provenance
comparison correction, not new gameplay or saved World authority.

The earlier `paid-complete-city-ks150fr6/failure.json` and
`dev38-debug-01-proof/default37-preservation-result.json` remain **FAIL** records
of raw report comparisons that encountered different opaque Recovery names.
The later provenance-aware Rule37 verification separately proves all six
creator artifacts—including the paid plan, early saves and witness JSON—remain
byte-identical; only the verified name identities and actual process-replay flag
differ in report comparison. No failed record is overwritten or reclassified.

The earlier38 event prototype separately passes ten children in395.39s with600s
per child and6060s outside. The paid visual corpus retains165 exact ordinary
checkpoints; visual/luxury/reconfiguration replays and missing/shifted receipt
controls use exact54 manual/Recovery payloads. The retained37 event run passes
its own ten children in about385s with schema53. Older three-configuration
Rule36 event passes remain historical evidence, not final38 matrix results.

Within the failed03 Debug suite, the actual Rule36, Rule37 and Rule38 event
cases also pass separately in356.50s,388.36s and387.29s. Their retained roots
are `checkpoint-events-z64vl8ga`, `irrigated-checkpoint-events-9kkeqxqp` and
`irrigated-checkpoint-events-n8se2aam` under `.local/agri-mac14/`. The37/38
wrappers each complete all ten children with exact53/54 event/manual/Recovery
bindings. None of these passes supplies the unrun03 Release/sanitizer suites,
a successful full matrix, native input or human acceptance.

The matching05 Source-map Debug check passes empty Rule38/schema54
create/save/fresh restore and64 actual ticks on Xia and Loulan, with full
canonical roundtrips. It linked the18 completed fresh `close05-debug` archives
while the rest of Alpha05 was running; its build binding names the actual Alpha
driver and freeze `78735142a4b8e290188e5715c92f1c971f1566e1ed26a5fb100313ffcab4a4fb`.
All931 technical source properties match that freeze; the15 Original inputs
and18 archives retain bytes/mode/mtime before and after the probe. The actual
observations report SHA is
`aba1f7b8340e21ac73e05c20feb66ff080ae81440b64c85371cb84a4f0b62130`.
This bounded two-map check does not establish general map playability, a full
Alpha05 or native acceptance.

No successful paid starter is claimed on either map: Xia records
`REFUSED_UNPUBLISHED_CANDIDATE` for an actual wildlife/Hunter/current-begun claim
after36 Roads (72 Funds). Loulan records `REFUSED_LAYOUT` for the missing legal
empty24×13 level area before mutation. Neither refusal is bypassed or published
as a city. The earlier `maps38-01/debug-final-04` build-bound result and
`maps38-01/debug-prototype-01` prototype remain separately retained evidence;
neither receipt is relabelled as final05.

Private receipts below are independently hash-bound. Overall Alpha03/04 FAILs,
individual passing subcases and final05/native06 scoped passes remain separate.

| Actual scope and outcome | Private receipt | SHA-256 |
| --- | --- | --- |
| Completed05 source freeze | `.local/agri-mac14-close/final-05/frozen-source-v1.json` | `78735142a4b8e290188e5715c92f1c971f1566e1ed26a5fb100313ffcab4a4fb` |
| Actual05 process start | `.local/agri-mac14-close/final-05/alpha-process.json` | `f113c26ea6a4a672afea6c3a9ae9ef656596b83b8a09ab2b08c0554c0d209a71` |
| Complete cold Alpha05 PASS | `.local/agri-mac14-close/alpha-final-05.json` | `d60a3044cee8b38a8f9cc17bee583f344d7fc53a58216f6580d75b85f7478804` |
| Alpha05 complete451×3 and unchanged guards | `.local/agri-mac14-close/final-05/alpha-verification.json` | `26b7497a9d4a86f923f9e7e21c0561cdd87f3eb393cd8a848e28e5c6eb854340` |
| Matching05 independent core/historical and unchanged guards PASS | `.local/agri-mac14-close/final-05/independent-verification.json` | `d66b4bdeddccc539d2327636641a9dd10f2cab54cbe31e296b4153c702827ad0` |
| Direct compiled Release QA-observer100k/RSS PASS | `.local/agri-mac14-close/memory38-05/direct-release-01/measurement.json` | `c03d6ff38699c8e8e8b003821bf742671aba60b1f98f5f561740b58420d91460` |
| Once-only complete post05 controller PASS | `.local/agri-mac14-close/final-05/root-after-alpha-01/result.json` | `3cbd8cb6212d7d7059c5c3b246c303f8594902099ca560a87a9dc59923277c68` |
| Implementation commit matches validated technical bytes; no rebuild claim | `.local/agri-mac14-close/final-05/implementation-commit-binding.json` | `dc4d6197dabbaea7a502d36781fb8e51a11044b1241b9e99927cd12e7365c3a7` |
| Native05 scoped controls/persistence with fallback art | `.local/agri-mac14-close/native-02/session-05/root-native-observation.json` | `891fb3aca7970a4b1c82a95f7ddc32f7f153534e5ce395a6dc17219e1a2e7ea5` |
| Native06 scoped qualified art/persistence and unchanged guards PASS | `.local/agri-mac14-close/native-03/session-06/root-native-observation.json` | `7609de4ba0d96ad18c198d30bac02068bca887d873149d5b1f5b8e5957004fe5` |
| Actual05 Debug451/451 PASS | `.local/agri-mac14-close/close05-debug/alpha-ctest.xml` | `e7ddfa70a59238a74792399d1a49caafb63655925b15d15c58c226f256af1185` |
| Actual05 Release451/451 PASS | `.local/agri-mac14-close/close05-release/alpha-ctest.xml` | `a1674e4149ba20d1718b6a70411ee52169cf78ec7e792403b57c48e7a931d004` |
| Actual05 sanitizer451/451 PASS | `.local/agri-mac14-close/close05-sanitize/alpha-ctest.xml` | `57d3a5cea30fd08af6ba5e486520f4cec36b2ce035e2cd565f108a103fbecc35` |
| Actual05 Debug paid38 five-child PASS | `.local/agri-mac14/paid-complete-city-e1rijls_/result.json` | `30fc94f201633c2c11061e145157e93c8fa3da44cf653d1a0360b67614346261` |
| Actual05 Release paid38 five-child PASS | `.local/agri-mac14/paid-complete-city-pcdvojm4/result.json` | `9bec0539e6fa24e8e615df6fb5d26c6cbd09d2717971cb7b12b688ebcc847b3d` |
| Actual05 sanitizer paid38 five-child PASS | `.local/agri-mac14/paid-complete-city-toh4i7l4/result.json` | `0acfbcb6e80a50c08f1198c752fdef1b857f151c8a71866dad2874ba17a0c243` |
| Sanitizer fresh0/SliceV1 distinction | `.local/agri-mac14-close/final-05/root-sanitize-paid-details-v2.json` | `19d9f16e00ac2507d07359fd4512b8f7b0d38c39ff96b1854ac5965bb327ff0b` |
| Thirty individually opened Release Rule36 software PNGs | `.local/agri-mac14-close/final-05/release-visual-review.json` | `2756c072c530bd4e9530c1bacd73314a7c4480cbea2236b48855dfbdbb9900f9` |
| Actual retained03 core74×3 preflight | `.local/agri-mac14-close/final-03/core-preflight-verification.json` | `000dca8c9adc387bd1998888208f1cb0bb6d20c56317cd197db40dcd0337e481` |
| Explicit reviewed public-core publication | `.local/agri-mac14-close/final-03/core-publication.json` | `d872c9e59b825794c4703644a52a55698c07cd75e5307861d7115176e04b3636` |
| Actual03 Debug paid38 five-child subcase | `.local/agri-mac14/paid-complete-city-5fti1q4_/result.json` | `e8aa6fbe5e84055837f7b0a06339a47bf71e5790a9a59d7248112a234a6e7abd` |
| Actual03 Debug event36 subcase | `.local/agri-mac14/checkpoint-events-z64vl8ga/result.json` | `8fb49ec0efd979d0be31ad7f135c5d827ee4b87b672daac95d6f4f531cea6022` |
| Actual03 Debug event37 ten-child subcase | `.local/agri-mac14/irrigated-checkpoint-events-9kkeqxqp/result.json` | `e4239dfd02d0cc57be68dbe6a917750ba500a6735886aaf0b9d43446e2c74690` |
| Actual03 Debug event38 ten-child subcase | `.local/agri-mac14/irrigated-checkpoint-events-n8se2aam/result.json` | `9784f0b718341ac7e04b73f54b1e5ca02675110264ee3188a7355e8dd2440802` |
| Actual04 Debug451/451 PASS | `.local/agri-mac14-close/close04-debug/alpha-ctest.xml` | `c727d3b14ba14608f8f75120bfb2d029a208097d3fd80aeeee1a5fcf2986b900` |
| Actual04 Release451/451 PASS | `.local/agri-mac14-close/close04-release/alpha-ctest.xml` | `3c69e4edfa0150441840f8f215c6555c34af95234ca51fd864f48167c6ca0fa8` |
| Actual04 sanitizer450/451; one FAIL | `.local/agri-mac14-close/close04-sanitize/alpha-ctest.xml` | `26b9f034c2b0121614a4f36f7bef42f017c5aae12e24c4e2385950c0030bf521` |
| Retained full Alpha04 FAIL | `.local/agri-mac14-close/alpha-final-04.json` | `2286ebc7ef0f8d0631eaac2f56146a12ea46fa33867b375583e070d932e413e6` |
| Actual04 raw600s Creator timeout | `.local/agri-mac14/paid-complete-city-atu4s2h6/failure.json` | `fa8b77a2f002656c319492a9f475d54c3859c9288473c7d33ce40d1235692399` |
| Post04 controller FAIL with no stages | `.local/agri-mac14-close/final-04/root-after-alpha-01/result.json` | `012cdb787965a9f19c7955f2077f8e46521e0749df0605deecd01dd21bcbfc93` |
| First private ASan cache prototype only | `.local/agri-mac14/perf05-cache-sanitize-02/whole-city.json` | `063cfc93843d9ae7b4f3e0e03c1cd549d73fb5b9d73cf2505269819e11eae8d3` |
| Second private ASan cache replay only | `.local/agri-mac14/perf05-cache-sanitize-replay-02/whole-city.json` | `db68b2169a30c752798ab092137c0f7f4285d335fd86b21ab79d1a97d0573bfc` |
| Combined private two-process ASan prototype PASS | `.local/agri-mac14-close/perf05/assessment-cache-01/sanitize-prototype-02/verification.json` | `8acabfbfe09cfe7451d26e711868c21c75a914b0ef300cc2eee513cdc427a201` |
| Paid38 five-child fresh0 prototype | `.local/agri-mac14/paid-complete-city-c6bmef3n/result.json` | `ea2a8cb63c13dc2d5858372fc511c375b568179ed1b6d78b28ac94a7664fc083` |
| Event38 ten-child prototype | `.local/agri-mac14/irrigated-checkpoint-events-wx0umn7m/result.json` | `aa49d0ae8522505b6c7ae004bebdf4e9fb54fe32c80be0eed814492f99771525` |
| Retained event37 ten-child prototype | `.local/agri-mac14/irrigated-checkpoint-events-wse63x9n/result.json` | `85faa8baa8bf217996c95cf3b067622ee8c21aaa947f1d0e583a7723b25770bc` |
| Genuine default37 artifact preservation | `.local/agri-mac14-close/dev38-debug-01-proof/default37-provenance-aware-verification.json` | `685d3f71403061e718cee93598ddd7c0dfcd30ad4ab66f2bdcd4c0e4e17fe0e2` |
| Matching05 Debug empty source-map38 check | `.local/agri-mac14-close/maps38-01/debug-final-05/verification.json` | `657e507d1923296f6deee1860c0f287687cce0a5c3d83b8ae07aa55865bd69b1` |
| Matching05 map source/build binding | `.local/agri-mac14-close/maps38-01/debug-final-05/frozen-build-binding.json` | `12c881ccd4701ceaf1e8e680323d3d1081cfe9ab086b965be8ab797e8aea0ca6` |
| Retained matching04 Debug empty source-map38 check | `.local/agri-mac14-close/maps38-01/debug-final-04/verification.json` | `9b66af1ce71821d946a016b66abfb021f17d0b4ace8d5ae0234f2c7494f31e2c` |
| Retained matching04 map source/build binding | `.local/agri-mac14-close/maps38-01/debug-final-04/frozen-build-binding.json` | `c2da89b906d7b01252a5952cef9d85147b687945cb14849747e6997552cd6830` |
| Retained empty source-map38 prototype | `.local/agri-mac14-close/maps38-01/debug-prototype-01/verification.json` | `68d877d025748e4cc241ef58744ac5728b20431afebc33c2f5425b85a227e7e5` |

### Historical Rule36 baseline and retained attempts

The merged PR76 evaluation uses base `915cfaa2ca5f651a5d7b9f45e7cdb0bdb8c089e4`,
**Rule36/policy3/schema52**. Its frozen 912-file source/test/resource manifest is
`a0f138ea63434707b4f663d905d0dedda625deaf1f4fe0301d806a2af463875d`.
It additionally binds the public core report SHA
`ca1b698d4bf0379fdcb4dfc733f5938defcafe97a3a8d1b78c7111b786829039`.
Only transient validation allocations and QA scenarios change; there is no new
gameplay generation, saved authority, migration, default or budget increase.

That baseline's complete public Alpha **passes 437/437 cases in each of Debug, Release
and ASan/UBSan**, with no skips. It ran from three new cold arm64 builds and
retained all 435 prior cases plus the allocation and explicit V2 regressions.
The result is `.local/agri-mac14-perf/alpha-final-02.json`, SHA
`039ba35a14f81530eada72a2a9a90b1d420763a92f24e18d61f5d761ae3f3f25`;
the supervisor confirms one complete run, exit0 and unchanged source, public
core-report, Original, prompt and historical guards. General-profile100000-tick
endurance/12 JSON roundtrips per configuration,3000-frame Debug/sanitizer stress,
100 menu sessions, actual-data smoke and Release arm64 checks also complete.
This establishes regression evidence for that historical frozen source, not the
931-file Rule38 candidate above. The Rule36 native results are recorded below;
they do not cover Rule38. Both earlier failed Alpha attempts remain retained.

Independent probes linked to these final builds also pass 74 cases per
configuration, preserving 46 parity /18 corrected /6 unverified /4 unsupported
classifications and literal current public-report bytes. Historical Rules24–35
retain all246 artifacts/137 paid saves. The independent Rule36 continuation
reproduces24000 ticks,20 checkpoints,40 canonical/roundtrip files, six Recovery
payloads, the paid plan and complete work trace exactly.

The final-build paid observer separately completes100000 further ticks in all
three configurations and a second Release process. Initial/final saves, twelve
canonical/Recovery checkpoints and the whole deterministic telemetry are
byte-identical to the preserved pre-optimization continuation. Its actual
seven-Food/meal consumption and negative Funds/devolutions remain unchanged;
`gameplay_coverage` stays PARTIAL. Source/core-report/Original/prompt and
historical guards match before and after these proofs. Private receipts are
`run-02/independent-verification.json`, `run-02/continuation-verification.json`
and `run-02/full-v2-matrix-verification.json` under `.local/agri-mac14-perf/`.

The prior PR75 technical evaluation used merged base
`a45edd38a4813ca07e4fc6de219fe388d4e2da78`, **Rule36/policy3/schema52**.
The 910-file source/test/resource manifest is
`054185413a085b29a38409dbd7d58605842e235ff1f971834349a74011bbd528`.
Gameplay, persistence, source models, defaults and the82/58 limits are unchanged.
The integration observer observes the existing World; it adds no inventory or commands.
Human checks remain **NOT_RUN**; use [HUMAN_PLAYTEST](../HUMAN_PLAYTEST.md).

Build the current source, then continue an explicitly supplied, legitimately
earned schema52 city into a fresh private directory:

```sh
./build/openemperor-agriculture-integration-acceptance \
  --data /absolute/emperor --input /absolute/earned-rule36.save.json \
  --output "$PWD/.local/agri-mac14/city-01" --ticks 100000
./build/openemperor-agriculture-integration-acceptance \
  --data /absolute/emperor --input /absolute/earned-rule36.save.json \
  --output "$PWD/.local/agri-mac14/replay-01" --ticks 100000 \
  --replay "$PWD/.local/agri-mac14/city-01"
```

Select `--complete-city` on both invocations for the separate
`paid-complete-city-acceptance-v1` QA contract. It requires one installed,
source-bound all-chain city, actual supply to21 paid Ditches, new House debits
of seven raw Foods, meals and all three luxuries, then at least20400 ticks
and two full seasonal-cycle windows after their joint maturity. Every full
window must renew actual raw-Food, meal and luxury consumption. Held edible
Food must remain positive; Mill raw inputs, active recipes, cargo and claims
are excluded from that reserve. Actual source-row FoodQuality evaluations,
devolutions, occupied households, worker bounds and tax/upkeep cashflow remain
visible. The finite retention gate covers occupied households and their
Common/Elite family, with no actual devolution accompanied by a FoodQuality
deficit; it does not assert uninterrupted highest-tier retention. Upward
progression excludes admission and downward `Evolution` journal entries.

This flag only observes the existing World. Its default-mode comparison must
retain all twelve canonical checkpoints and all pre-existing telemetry fields;
the separate-process replay must reproduce the complete assessment as well.
The four hostile-save controls must reject restore and write without changing
the earned final save. Exit2 means `PARTIAL`, not positive city acceptance.
An input save alone establishes no paid creator provenance.

The restored-session v1 contract retains its own time origin. In the actual
paid V6 timeline, Houses consume Meat at1213 and1672, before the first complete
nine-kind source return at12342. A mature Meals-first city can therefore consume
no additional raw Meat after its20000-tick checkpoint. Such a v1 run stays
`PARTIAL`; its report is not relabelled as whole-city acceptance.

The separate `paid-complete-city-from-zero-v2` QA contract observes an explicitly
selected fresh paid Rule37 or Rule38 city from actual World tick0. Its sealed observation starts with no
buildings, residents, Food or paid history and follows every real construction
command and tick. It requires the same consumption, retention, reserve,
workforce, finance and annual-renewal gates, with all nine physical source kinds
returned before actual joint maturity. Early raw Food consumption remains part
of that earned lifecycle when later Meals take priority. It adds no saved state,
Food, resident, timer, quantity or gameplay rule.

Select the creator's explicit `--whole-city-ticks 100000` option to retain its
ordinary20000-tick paid seed and then continue the same World to120000. A fresh
source-bound restore of that seed must stay exact on every continuation tick;
another process rebuilds the entire run from0. The separate `whole-city.json`,
maturity/year-window checkpoints and `whole-city-final.save.json` bind actual
World observations and canonical bytes. The ordinary restored observer must
reach that same final save. Protected37 retains its separate v1 Meat0 negative
control;38 reports its actual unchanged v1 criteria. The completed38 prototypes
and matching cold451×3 Alpha05 plus independent/RSS proofs are recorded above;
the scoped Native06 artwork/control/persistence proof also passes. Automated
pointer/small-window and human acceptance retain their separate open statuses.

The optional `--checkpoint-recovery` on the visual and latest-luxury tools
selects `qa-event-checkpoint-recovery-v1`. It publishes canonical manual saves
and an ordinary bounded Recovery history at actual work, loaded movement,
accepted receipt, Pump fire/recovery and exact year-boundary epochs. A fresh
World must restore each publication exactly. Replay independently earns the
required event identities and ticks; shifted or missing receipt checkpoints
are refused. Older Recovery payloads rotate normally after verification.
The `agriculture-event-checkpoint-recovery-real` test creates its seed through
the ordinary paid MAC10 tool, compares default and opt-in canonical state,
then runs separate replays and both damaged-plan controls. This is API-level
Save/Recovery evidence; native F5/F9 remains the distinct check below.

The input map/difficulty/model are bound by exact restore. Duration is bounded
20400–200000 ticks; existing outputs, duplicate arguments, wrong maps and
historical generations are refused. A valid save alone does not prove its paid
creation: retain and independently replay the creator's actual command plan.
The observer runs no commands after restore. It streams deterministic samples
every816 ticks, retains twelve canonical JSON/Recovery checkpoints and checks
an independent restored World. A separate process must reproduce the complete
initial/final canonical bytes and telemetry, excluding measured timing.

For each Food kind, actual source-return/unload or completed Mill output equals
physical stock + real transit + House consumption/processor debit. Field
harvest and loaded returning Growers are outside inventory until source return.
New House consumption is measured against the input counters. Goods/Aux,
residents, staffing, fire, paths, reserved channels and World invariants are
checked separately. The report's **technical `status` and `gameplay_coverage`
are distinct**: exit0 never means missing Tea, meals or high-House retention
passed. `food_and_meal_maturity_tick` means new consumption of seven raw Foods
and a meal; it does not establish luxury maturity or a House stage.

The measured paid Chengdu continuation starts at tick24000 and runs100000
further ticks, crossing ten year boundaries. Actual new House consumption is
Wheat154, Millet36, Rice29, Cabbage31, BeanCurd168, Fish587, Meat45 and grade2
Dinners910. It retains37 lifetime bodies/42 channels; the separate process
reproduces initial/final saves and the entire telemetry exactly. Twelve
canonical/Recovery checkpoints pass. The diagnostic Debug run measured mean
primary tick101µs and process peak RSS112MB; concurrent compilation affects
wall-clock values, and this is no performance threshold or leak proof.

This is **not a sustainable-city success claim**: Funds reach−18180 with30
House devolutions and no burning-House ticks in this continuation. All source,
transit and consumption equations remain conserved. The city contains no
Silk/Lacquerware processors or sufficient high-House providers, so its luxury
coverage is partial. Do not interpret absent current-row demand as a failed
House delivery.

The luxury tool separately accepts `--latest-agriculture` with fresh MAC14
outputs; its historical default remains Rule29/schema45 under MAC04 outputs.
The original V1 latest-only Xia plan omits redundant purchases explicitly listed in
its report. It pays normal prices, retains the supplied model and uses the
current physical/seasonal Food authority. Actual100000-tick observation reaches
Elite15 and consumes Silk/Lacquerware, but **Tea remains zero**. At the first
Elite15 progression opportunity all non-DES next needs pass and FoodQuality
is80, while actual DES66 misses70. Further progression needs DES80; this
particular plan provides no Tea-eligible House. Tea40 is physically produced
and stored, not consumed. Later off-season Food loss causes further devolutions.
Both actual Millet Farms are fully staffed; final FoodQuality is0 and Funds
are−28151. No luxury maturity or20400-tick post-maturity retention is earned.
This is a measured player-plan gate, not a universal impossibility or a reason
to alter source thresholds, grants or historical saves.

A separately selected `--latest-agriculture --latest-plan-v2` player plan now
executes that bounded next scenario. It retains the paid Daoist/Buddhist shrines
and nearer southern Market, omits the other southern Market and buys two
ordinary complementary-season Wheat fields on the existing Farms. Every
purchase, parent binding and prepared physical Grower route is checked against
World; no admission, price, staffing, work or limit exception is added.

All three fresh follow-up creators and separate seed-to-final replays pass. Tea21,
Silk45 and Lacquerware38 are actually consumed by Houses; maturity17992 is
followed by20400 real ticks, ending at38392 with60 bodies/57 channels. Minimum
Funds are2116 and final Funds3772. Post-maturity taxes15067 minus upkeep14600
leave467, with Funds3305 at maturity and no later construction. The creator's
four canonical checkpoints and command list match across configurations and
also match the earlier private plan experiment byte-for-byte. Both additional
Wheat fields actually harvest132 portions each. V2-only SHA-bound checkpoint metadata records
QA plan provenance; it grants no saved authority. Missing/wrong metadata or a
known V2 replay without its explicit flag is refused before output publication.
Rule29 and latest V1 acquire no required sidecar and keep their own scenarios.
A separate latest-V1 replay without a report sidecar reproduces its old tick6304
canonical endpoint and retains its actual PARTIAL gameplay result.

To reproduce the distinct V2 proof with the supplied unchanged Normal/Xia data:

```sh
./build/openemperor-luxury-progression-acceptance \
  --data /absolute/emperor --latest-agriculture --latest-plan-v2 \
  --output "$PWD/.local/agri-mac14/luxury-v2-01" --ticks 30000 --hold 20400
./build/openemperor-luxury-progression-acceptance \
  --data /absolute/emperor --latest-agriculture --latest-plan-v2 \
  --output "$PWD/.local/agri-mac14/luxury-v2-replay-01" --ticks 30000 --hold 20400 \
  --input "$PWD/.local/agri-mac14/luxury-v2-01/seed.save.json" \
  --expected "$PWD/.local/agri-mac14/luxury-v2-01/final.save.json"
```

This is **finite luxury/finance acceptance, not uninterrupted Elite17 retention**.
The city records109 total devolutions, including69 after maturity, and zero
burning-House ticks. Elite39 has8 post-maturity devolutions and spends only7803
of20400 ticks at17; it ends at17 with FoodQuality0 versus required70. Only Wheat
and Millet feed this plan. It does not integrate Rice/Cabbage/BeanCurd/Fish/Meat
or meals, and does not establish a stable all-chain city or Original parity.

The latest36 source-map matrix passes exact map rules and empty schema52
save/read/fresh restore on supplied Xia, Chengdu and Loulan. Chengdu's ordinary
paid starter executes87 commands, spends1404 and retains10596 Funds at tick0
with no residents. Loulan refuses the missing legal empty24×13 level area.
Xia's fixed starter road plan overlaps actual wildlife after36 paid Roads in
an unpublished candidate. The helper documents sequential candidate construction;
MenuSession publishes only after successful initialization and discards failed
candidates. The private direct-call probe records its partial candidate, not a
false claim that this helper itself is transactional. These checks establish
bounded start/persistence support, not every commodity/layout or observed menu
publication behavior.

The milestone matrix distinguishes historical feature acceptance from current
Rule38 closure. The matching cold451×3 Alpha05, independent proofs and external
RSS check pass, as do the scoped Native05/06 controls, artwork and persistence
checks. Automated native pointer/small-window and human acceptance remain
unverified/unrun. Alpha04 remains FAIL. Historical evidence never migrates a
save or proves a newer generation's city stability.

| Milestone | Rule/schema boundary | Evidence and remaining scope | Result |
| --- | --- | --- | --- |
| MAC04 luxury | Historical29/45 and V2 plan36/52; current38/54 | Historical V2's levels/devolutions remain recorded below. Current paid38 consumes Tea/Silk/Lacquerware in all ten post-maturity years, retains the occupied luxury cohort and passes all14 criteria with positive reserves/Funds. No uninterrupted Elite17 or universal retention claim. | PASS finite current/historical scope |
| MAC05 multiple fields | 30/46; inherited through38/54 | Historical paid shared-labor/five-crop and independent14k suites pass at unchanged240s deadlines. Current38 earns all five physical crop returns and House debits in the integrated city. | PASS |
| MAC06 physical Growers | 31/47; inherited through38/54 | At-field work, loaded return, reservations, actual source receipts and independent persistence pass; current38 also proves the earned early harvest/return. No raw Actor26 parity claim. | PASS |
| MAC07 seasons | 32/48; inherited through38/54 | Nine crop windows and expiry/return guards pass. Current38 completes ten full post-maturity years, with repeated raw/meal/luxury debits, minimum edible reserve60 and nonnegative Funds; historical shortages remain recorded. | PASS bounded mechanics/integrated city |
| MAC08 water productivity | 33/49; repaired admission37/53, inherited38/54 | Matched wet/dry work,21-cell mechanics, Pump fire/recovery and carry/clipping pass. Current38 has31 supplied ditches and exact early earned-growth/return proof. No Original yield claim. | PASS bounded mechanics |
| MAC09 processing | 34/50; inherited through38/54 | Historical grades1–4 ingredient/arrival suites pass. Current38 physically produces/delivers grade4 meals and renews meal debits in every full year; no FoodQuality-deficit devolution. | PASS |
| MAC10 Warehouses | 35/51; inherited through38/54 | Typed physical input/output, return room, actual Market/Shop receipt and exact persistence pass, including the current integrated city's sole Food account. | PASS |
| MAC11 reconfiguration | 36/52; inherited through38/54 | Paid leaf drainage/removal/rebuild, hostile saves and explicit current-generation event/Recovery replay pass. Source/stock-owner retirement remains deliberately refused. | PASS scoped contract |
| MAC12 presentation | Historical36/52; current38/54 | Earned165-state event corpus and pure-frame checks pass;30 actual Release Rule36 PNGs are opened. Native06 opens qualified House/building/road art at1×/2×/4× in38. Unqualified art/animation retains authored fallback. | PASS scoped presentation |
| MAC13 input | Historical36/52; current38/54 | Shared cancellation/Help/scripted paid input pass. Native05/06 verify38 menu8, Help, pan, zoom, large resize and byte-exact F5/F9. Automated pointer/picking and600×400 remain NOT_VERIFIED; human NOT_RUN. | PASS scoped input |
| MAC14 complete city | Historical36/52; explicit38/54 | Cold Alpha05 passes451/451×3 and paid38 all14 fresh0/replay at unchanged600s San Creator limits. Matching74×3/historical, direct100k QA-observer/RSS and scoped Native06 qualified-art/persistence guards pass. Old03/04 FAILs and native36 remain separate. | PASS finite technical scope |
| User human playtest | Explicit selected generation | Follow HUMAN_PLAYTEST only as manual observations; no automated run fills these rows. | NOT_RUN |

The prior unchanged public Alpha ran once on three fresh arm64 builds:
Debug **435/435**, Release **435/435**, ASan/UBSan **434/435**. No registered
case was skipped or retried, no assertion or deadline changed. The full Alpha
result is **FAIL**, retained at `.local/agri-mac14/alpha-final-01.json` with SHA
`8d0ae508d79a693fa7f27276273d7a968b07c5dfbe6e1a713c9f52840c958f2a`.
Its source, Original input and historical before/after guards match.

The sole failed case in that prior run was `original-multi-field-agriculture-real`. Its Python
wrapper kills a child after240 seconds. The sanitized creator took234.13s;
the replay completed all14000 ticks and wrote exact final/roundtrip JSON and
Recovery payloads, but did not finish its final Recovery comparison/report.
The five corresponding creator/replay JSON payloads match literally, with final
SHA `97017f9b5ab57060b06cb167150a9cbb6ed2a0604ee3c959de84f9896b0a0033`.
Recovery metadata committed about0.46s before the deadline. This establishes
a narrow runtime-headroom failure, not a demonstrated gameplay divergence or
sanitizer finding; exact host/thermal/code-layout attribution is **UNVERIFIED**.
The follow-up profiles the real replay and reuses one local navigation visit
plane per validation, clearing only each successfully checked path before the
next courier. It preserves all existing checks and their order. The shared
fixture helper avoids temporary strings for successful literal checks, while
retaining the original dynamic-message signature and exact failure text. The
Multi-Field diagnostic shares one immutable snapshot between its two unchanged
validators. The focused new-source ASan/UBSan wrapper passes both14k processes
at the original240-second child deadline; all8 canonical/roundtrip files match
the old creator exactly, and its Recovery assertions complete. This scoped
pass does not reclassify the retained prior full-Alpha failure.

The first follow-up full attempt is separately retained at
`.local/agri-mac14-perf/alpha-final-01.json`: all three builds completed, but
Debug passed436/437 with `original-rules-parity-contract` rejecting the stale
public `World.cpp` source fingerprint. Release/sanitizer CTest did not run after
that failure. Three actual independent74-case comparisons then passed with
unchanged classifications, observations and canonical vectors; their portable
reports agree exactly. Only that source fingerprint changes in the public
report. All30 parity-contract controls pass after the evidence refresh. The
replacement full run uses new cold build/output paths and binds the refreshed
report in its freeze; the first failure is not relabelled or resumed.

In the prior PR75 evaluation, additional checks used a separate, explicitly
**incomplete-Alpha** scope. Their passes did not reclassify its failed full run.
Those independent core probes passed74 cases per configuration with unchanged
46 parity /18 corrected /6 unverified /4 unsupported classifications and literal
then-current public-report bytes. Historical Rules24–35 retained246 artifacts/137 paid saves;
the Rule36 replay retained24000 ticks,20 checkpoints,40 canonical/roundtrip files,
six Recovery payloads, the command plan and entire work trace byte-exact.

The retained Rule36 closure native probe confirms actual **Metal/Cocoa/SDL3.4.14**
from81 retained raw events, with no overwritten records. It loads an earned
Grower-cargo city at1715, saves exactly, steps to1716, saves, steps to1717 and
uses native F9→1716/F5 with complete canonical equality. Held-arrow camera,
1×/2×/4× zoom,1100×700 and5055×1378 windows, nine Help pages and reverse page
navigation are observed with the validated Release executable. Opened CUA
screenshots are visually inspected; no retained native PNG is claimed.
The requested click `[946,360]` arrives at SDL as
`[947.6875,580.43359375]`, selecting a different UI tool while command sequence
154 stays unchanged. Native automated pointer/inspector selection is therefore
**NOT_VERIFIED**, as explicitly permitted by MAC13/14 for bad upstream input.
This does not imply a game coordinate defect or human acceptance. The source
save and Original input properties remain exact. Raw log and receipt:
`.local/agri-mac14-close/native-01/verification.json`; see the
[native-input contract](input-reliability.md#agriculture-input-and-help-agri-mac13).

The prior native probe visibly loaded the earned Chengdu tick1715/loaded
Grower city, handled OS keyboard Save/Load and opened Help. Final private F5
bytes equal the protected source checkpoint. Its forced Cocoa/Metal backend
request was not confirmed from retained raw renderer logs: the paused process
remained open with buffered stdout after desktop automation aborted before
PageDown dispatch. Exact single-step tick, Help navigation, camera/zoom and
valid automated mouse remain **NOT_VERIFIED / NOT_RUN** in this probe. Screenshots
were opened in the conversation; no retained native PNG artifact is claimed.
The earlier MAC13 native evidence below remains its separate historical run.
That prior probe establishes no additional native acceptance; no human acceptance,
installed package, notarization or release is claimed.

During that prior failed-Alpha evaluation, public Alpha helpers separately passed general-profile
100000-tick endurance with12 real JSON roundtrips in each configuration,
3000-frame Debug/sanitized render stress,100 menu sessions, the actual-data
Industry/City-v11 supply/tax/resume smoke and Release arm64 verification.
Those were additional scoped results, not a resumed or completed full Alpha.

The prior Rule36 observer independently passed100000-tick continuation in all
three then-matching fresh builds. Their complete initial/final JSON, twelve
canonical/Recovery checkpoints and deterministic telemetry are literal-equal;
a separate Release process reproduces them again. Every configuration also
reproduces the same latest-luxury canonical final/commands and **PARTIAL**
Tea/retention result, and the unchanged default Rule29 tool repeats the original
paid mid-cargo2284→maturity4477 endpoint exactly, including hostile saves and
Recovery. All frozen910,330 source-city checkpoints, supplied inputs, old
archives and historical before/after guards match. The registered timed-out
case was not rerun in that prior evaluation. The present source-fixed complete
Alpha runs it normally:47.322s Debug,33.011s Release and277.373s sanitizer for
the entire Creator+Replay Python wrapper. Each child retains240s and CTest
retains600s. No deadline, test assertion, model or gameplay rule changed.

## Agriculture input and Help (AGRI-MAC13)

This is input/UI work on the existing Rule36/policy3/schema52 World. It adds
prepared, bounded Help pages and read-only diagnosis; it allocates no new
gameplay rule or save generation. The
[input contract](input-reliability.md#agriculture-input-and-help-agri-mac13)
describes cancellation after a second invalid press and the bounded observer.

After building the current source, run the focused controls and presentation
checks:

```sh
ctest --test-dir build --output-on-failure \
  -R '^(input-coordinate-contract|input-diagnostics-bounded|menu-input-boundaries|sandbox-input-reliability|agriculture-help-layout|agriculture-reconfiguration-presentation|agriculture-visual-presentation)$'
```

`agriculture-help-layout` checks that every controls topic remains reachable
through pagination at 900×600 through 1920×1080 and 1×/2× UI density, with only
complete contained rows and matching visible button rectangles. Navigation
reuses prepared strings/geometry. The input suite covers a valid armed press,
second invalid Down, later valid Up, and a subsequent valid click; cancellation
must retain the complete World, funds, IDs and command sequence. Existing
coordinate tests retain fractional/viewport/logical-scale cases and actual
window resize; synthetic logical scaling is not physical Retina acceptance.

The bounded diagnostics regression covers typed actor channel/lifetime and
source/target, channel reuse, I/O attempt versus successful F5/F9 generations,
the fixed non-text control whitelist, motion coalescing and the 512-record
ring. Help keyboard and UI actions use production handlers; actual paid
construction, actor picking and state inspection remain separate from pure
layout tests. Paused frame/hover checks must retain zero World, I/O, decode,
upload and navigator counters and unchanged prepared Help/actor geometry.

For native checks, use an explicit earned Rule36 save copied into a fresh
ignored test root. Never load a protected checkpoint directly for an F5 check:
`--load-sandbox` makes the loaded file the save target. The ordinary menu's
`--app-root` is a separate menu-only option. Enable
`OPENEMPEROR_INPUT_DIAGNOSTICS=1`, keep stdout input JSON and platform stderr in
separate private logs, and record the actual Cocoa/Metal renderer and measured
window/pixel/output dimensions. Delivered OS keys/mouse, queued SDL and direct
handler events must be reported separately; `(0,0)` or mismatched automation
delivery is **NOT_VERIFIED**, not a reason to add offsets or bypass a gesture.

Full Debug, Release and ASan/UBSan validation uses isolated build/report paths
and the unchanged Alpha pipeline above. Preserve failed attempts, inventory
and raw JUnit; a later selected retry is not a clean full-suite run. The MAC12
433-case results below are their historical snapshot, not MAC13 results.
The [manual mouse checklist](testing-input-acceptance.md#agriculture-rule36-input-checklist-agri-mac13)
remains **NOT_RUN** for the post-MAC14 human playtest.

MAC13 recorded a full Alpha pass against the same 909 frozen source, test and
resource files, manifest
`ffb24b680e5af940c38dd8ea212186504f236fd79113b0e357341e468fe7396d`.
Fresh isolated Debug, Release and ASan/UBSan builds each passed 434/434 tests,
without failures, errors, skips or selected retries. The unchanged public
Alpha entry point also passed 100,000-tick endurance with 12 JSON roundtrips per
configuration, 3,000-frame Debug and sanitized render stress, 100 menu sessions,
actual-data Industry/City-v11 supply/tax/resume checks and Release arm64
verification. Protected Original inputs and historical artifacts stayed exact.
All 30 fresh 900×600 Help pages were opened through indexed unscaled sheets;
ten full originals were additionally inspected. The source remains
Rule36/policy3/schema52; this validation produced no package or release.

Independent core probes reproduced 74 cases per configuration with unchanged
classifications and literal public-report bytes. Historical Rules24–35 retained
246 artifacts, including 137 paid saves. The old Rule36 replay completed 24,000
ticks and 20 checkpoints, with 40 save/roundtrip files, six Recovery payloads,
the command plan and complete work trace byte-identical. All source, Original
input and baseline before/after guards matched.

The recorded MAC13 native keyboard probe used actual Cocoa/Metal at 1100×700
with an earned Rule36/schema52 Chengdu checkpoint at tick 1715. Its retained
46-event log records two successful F5 saves, two F9 restores, a real single
step to 1716, play to 1882, restoration to 1715 and zoom 1×→2×→4×→1×. Final private
F5 bytes equal the protected earned checkpoint. Help and its next page were
also opened and inspected through the native window. These are OS keyboard
and rendered-UI observations, not queued SDL input.

The pointer automation request returned `noWindowsAvailable`; native mouse
delivery remains **NOT_VERIFIED**. The retained keyboard run has no button
events or actor picks. An earlier probe's post-quit AX query relaunched the
app and lost its raw log; relevant keys were repeated in the retained run,
and subsequent launches use separate fresh log directories. Screenshot
observations remain separate from raw-event proof. No game coordinate or
keyboard-layout mapping was changed to accommodate the automation.

## Agriculture state presentation (AGRI-MAC12)

This is presentation of the existing explicitly selected Rule36/policy3/schema52
World. The [building](building-visual-profile.md#rule36-agriculture-state-presentation-agri-mac12)
and [walker](walker-visual-profile.md) matrices distinguish qualified Original
art from authored geometry; no new gameplay generation is allocated.

```sh
ctest --test-dir build --output-on-failure -R 'agriculture-visual|agriculture-actor|agriculture-fallback'
python3 tests/test_agriculture_visual_replay.py \
  --executable "$PWD/build/openemperor-agriculture-visual-acceptance" \
  --seed-executable "$PWD/build/openemperor-food-warehouses-acceptance" \
  --view-executable "$PWD/build/openemperor-agriculture-visual-view-acceptance" \
  --data "$PWD/.local/gog-extracted/app"
```

The actual-data case repurchases an earned command plan into a fresh Rule36
city. It includes all nine crop kinds, multiple physical Food Growers, the
Hemp/plantation workers, Quay/Boat, Tent/Hunter, all three animal species,
Mill/FoodShop, Food Warehouses and actual Food couriers. Creator and separate
replay retain600-second child deadlines; CTest retains1860 seconds. The Python
audit independently derives saved crop/bonus/harvest/return equations, real
actor phases, complete command epochs and all required stage bands. Natural
Pump fire, actual Inspector arrival and a later real wet refill are separate
checkpoints. Save/roundtrip bytes and the entire replay trace must match.
The registered real-data case also exercises ten normal software views,
including a field with a promoted painter key, Food and Hemp ready80, loaded Grower,
Rice, Boat work/unload, Hunter return, wildlife and committed Mill work. Paid
identity and painter keys stay separate; all three zooms, typed pixel picks,
literal private F5 bytes and the12 purity counters are checked.
The Hemp-ready case requires the admitted last bank2463 at actual80/80,
preventing an unintended switch to fallback geometry at physical-pickup readiness.
Diagnostic pixel probes also cover the submitted rectangle when a visible
edge lies between the initial probes. Ordinary alpha/roof selection still
decides every click; some fields and docked actors are partly occluded. A
selected inspector does not prove that the whole body or its cargo is visible.

`agriculture-visual-state` and `agriculture-actor-presentation` cover actual
IDs, source staffing, saved work/cargo, pause, return and cold-restore poses.
`agriculture-fallback-pixels` checks drawn triangle pixels, four directions,
stationary phases, distinct work/unload art and3,000 pure frames. The normal
`agriculture-visual-presentation` case covers body/roof/actor selection at
1×/2×/4×, ready80, pause, exact F5/F9 and historical Rule35 isolation. Synthetic
fixtures and software pixels do not establish actual-data/native acceptance.

Use `openemperor-agriculture-visual-view-acceptance --help` for the read-only
actual-checkpoint companion. Supply explicit `--data`, `--resources`,
`--input`, fresh `--output`, typed `--domain` and actual `--id`. Select
`--renderer software` or native macOS `--renderer metal`; `--frames 3` checks
one pure frame per zoom, while `--frames 3000` runs the dedicated stress case.
The companion uses production painter/alpha picking, actual submitted bounds,
private exact-generation F5/F9 and one-step/reload continuation. Reports retain
actual overlaps, art provenance, resource measurements and all12 purity
counters. Open its PNGs; report existence alone is not visual acceptance.
Native Cocoa/Metal, scripted SDL events and the planned post-MAC14 human/OS
input playtest remain separate evidence tiers.

Recorded MAC12 validation covers the frozen 906-file source manifest
`c695b41a1362ae80d39377f77a056e50bd87c7dc0ce33a87acb219f660b46835`.
Debug and Release each passed all 433 registered tests without skips. The
ASan+UBSan suite passed 428 cases and recorded five signal-terminated cases;
those exact five subsequently passed a sequential rerun with unchanged
assertions, deadlines, executables and inputs. The original failed Alpha
report and JUnit remain preserved: this is cumulative coverage, not a clean
single full-suite run. An earlier ASan run found a lifetime error in the
acceptance helper, where a World transaction invalidated an iterated building
reference. Copying command identities before transactions fixed it; a fresh
sanitized 24,000-tick creator and separate replay each passed 165 checkpoints,
with exact final saves and complete traces.

Independent core checks reproduced all 74 cases in each configuration with
unchanged classifications and literal public-report bytes. Historical
Rules24–35 retained 246 artifacts, including 137 paid saves. A fresh old-Rule36
24,000-tick replay retained all 20 checkpoints, 40 save/roundtrip files, six
Recovery payloads and the complete work trace byte-for-byte. These checks used
the disclosed coverage-after-rerun gate; original inputs and baseline artifacts
remained unchanged.

The remaining unchanged public Alpha functions passed separately: 100,000-tick
endurance with 12 JSON roundtrips in all three configurations, 3,000-frame
Debug and sanitized render stress, 100 menu sessions, actual-data Industry
and City-v11 supply/tax/resume checks, and the Release arm64 architecture check.
No package or release was produced by this validation.

Actual-data presentation checks passed 165 cases per software and Cocoa/Metal
backend at three zooms. All 990 captures were opened through indexed contact
sheets and selected full originals; the 12 frame counters stayed zero, and
both backends separately passed 3,000 pure frames. Historical controls retained
all 25 Rule18/23 Walker images and all 54 field images byte-for-byte; all 25
Walker images and 18 fresh Debug field originals were opened individually.
These results retain the documented roof/viewport visibility limits and do
not establish Original animation parity or the later human/OS input playtest.

## Agriculture reconfiguration (AGRI-MAC11)

Select **R Reconfigure (36)** / `--agriculture-reconfiguration` for explicit
Rule36/policy3/schema52. The [support/drain/refusal matrix](original-economy/agriculture.md#safe-agriculture-reconfiguration-agri-mac11)
retains the sole Food/Goods/Aux accounts, immutable paid leaf histories and all
lifetime limits. This is authored removal, separate from Rule19.

```sh
ctest --test-dir build --output-on-failure -R 'agriculture-reconfiguration|original-safe-demolition|inspector-layout'
python3 tests/test_agriculture_reconfiguration_replay.py \
  --executable "$PWD/build/openemperor-agriculture-reconfiguration-acceptance" \
  --seed-executable "$PWD/build/openemperor-food-warehouses-acceptance" \
  --data "$PWD/.local/gog-extracted/app"
```

The independent Python case first earns a fresh actual-data seed command plan,
then repurchases its commands into a fresh Rule36 city. It never converts that
seed's Save or imports work/population/stock. Separate creator/replay processes
retain their own 600-second deadlines; the outer CTest case has 1860 seconds.
Outputs use fresh ignored directories. Each actual tick is checked for the
single twelve-kind Food equation, physical cargo/returns, paid budgets and
closed histories. Checkpoints cover idle and worked Field removal/rebuild,
partial/loaded pending Growers, a real Tea pickup/return, Pump/ditch cuts and
wet recovery, plus loaded Hunter/Boat/Food, active Mill and stocked Warehouse
refusals. `initial_work` must equal the real command-time observation and remain
immutable. Creator/replay traces and final canonical bytes must match.

World/Edge cases also earn a fully held32-portion Warehouse, an unrelated actor
crossing a candidate's current/begun footprint, real paid road repair during a
Field drain and normal resumption of paused loaded sources. Save/Recovery cases
cover pending/loaded/returned/closed/rebuilt states, shared labor, known wet
supply intervals, backdated requests/rebuilds, source-blocked closed geometry,
paired nullable closure fields, clipped-work forgery, closed Pump invoices/fire
and actual Inspector commitments. Rejected commands, restores and writes must
preserve live state, funds, IDs and supplied bytes. Historical51 writers/loaders
remain exact and cannot overwrite52.

`agriculture-reconfiguration-presentation` exercises normal R/pointer selection,
shared Drain/confirmation/cancellation, genuine loaded Growers, no-refund paid
rebuild, F5/F9 and pure frames at900/1280 widths. The real-window companion is
`openemperor-agriculture-reconfiguration-view-acceptance`: use `--input` with an
actual schema52 checkpoint and `--target` with its paid ID, fresh `--output`,
`--renderer metal`, and optional36-only `--width 900 --height 600`. It validates
normal selection and visible scrolled cargo witnesses rather than treating JSON
or screenshot existence as visual acceptance. Inspect the PNGs. Cocoa/Metal
render delivery, scripted SDL events and human/OS-input acceptance stay separate.

The frozen macOS arm64 source (891 files) passed all 425 cases in each fresh
Debug, Release and ASan+UBSan build, without skips. Full-data alpha passed
100,000 deterministic ticks and 12 real JSON roundtrips per configuration,
3,000-frame Debug/sanitizer render stress and 100 menu/session cycles. All 74
core comparisons passed against each matching fresh archive set; the numeric
cases and literal public report retain 46 parity, 18 corrected_bug, 6 unverified
and 4 unsupported classifications. This does not widen Original parity.

The actual Rule36 creator and separate replay each ran 24,000 ticks with 20
canonical checkpoints and identical trace/final bytes; their independent
real-data case passed in all three full suites. Fresh historical Rules24–35
comparisons preserved 246 artifacts, 137 paid saves and 28 actual F5/Recovery
byte comparisons. Older rule families retain their registered compatibility
checks. Native Cocoa/Metal passed 17 cases including 900×600, with 188 reviewed
PNGs and 564 pure frames whose 12 counters stayed zero. All 36 native guarded
files and all 15 supplied Original inputs retained their bytes, mode and mtime.
Human/OS-input acceptance remains NOT_RUN until the planned post-MAC14 playtest;
isolated native fire/zero-staff cases are also NOT_RUN, with staffing/fire
behavior covered separately by World tests.

## Food Warehouses (AGRI-MAC10)

Select **V Food Warehouses (35)** / `--food-warehouses` for explicit
Rule35/policy3/schema51. The [contract](original-economy/agriculture.md#food-warehouses-agri-mac10)
keeps the existing Warehouse construction and Goods/Aux account; only this
generation admits its additional bounded compartment in the sole Food ledger.

```sh
ctest --test-dir build --output-on-failure -R 'food-warehouses|food-processing'
./build/openemperor-food-warehouses-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --output "$PWD/.local/agri-mac10/paid-new" --ticks 24000
./build/openemperor-food-warehouses-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --replay "$PWD/.local/agri-mac10/paid-new" \
  --output "$PWD/.local/agri-mac10/replay-new" --ticks 24000
```

Use fresh output directories. `original-food-warehouses-real` independently
audits the creator and separate replay: actual Farm/Quay/Tent/Mill arrivals,
three simultaneously held raw kinds, Warehouse-only input to a fresh Mill and
Market, meal forwarding through a FoodShop and actual House consumption.
The full tick stream binds first receipts to observed accepted arrivals,
one-time work/debits, capacities32/per-kind4, cargo, return room and82/58 limits.
It checks a real loaded cut, paid repair and exact physical return; each child
retains600 seconds and the outer case1260 seconds. No inventory is injected.

World/Edge tests additionally earn a fully held32-portion compartment, genuine
zero staffing, natural fire and Food/Goods/Aux coexistence. Independent paid
Farm buffers avoid confusing a deliberately blocked producer with Warehouse
admission. Save/Recovery tests cover loaded outward/return phases, stock,
House consumption, malformed catalogs, impossible first-hop epochs, reused
transfer keys and protected historical50 targets. The normal UI tests cover
V/contextual legacy V, existing Warehouse construction, narrow scrolling,
actual cargo picking and F5/F9; the native tool is
`openemperor-food-warehouses-view-acceptance`. Inspect native screenshots and
pure-frame counters separately from synthetic SDL and human acceptance.

The frozen native arm64 source passed all 417 cases in each fresh Debug,
Release and ASan+UBSan build, without skips. Full-data alpha passed 100,000
deterministic ticks and 12 real JSON roundtrips per configuration, 3,000-frame
render stress in Debug and sanitizers, and 100 menu/session cycles. All 74 core
observations and public reports matched the merged baseline in every build.
The independent historical comparison preserved 205 artifacts and 110 paid
Rules24–34 saves byte-for-byte, including 15 actual Save/Recovery comparisons.
The actual Chengdu creator and separate replay matched 24,000 ticks each and
11 checkpoints: all four producer classes supplied the Warehouse, three raw
kinds were held simultaneously, and another physical trip supplied a fresh
Mill/Market or FoodShop before real raw/grade3 House consumption. The bounded
paid city used 26 bodies and 32 movement channels. Ten Cocoa/Metal checkpoint
cases passed exact F5/F9/Step and cargo picking, with 97 inspected captures and
291 pure measured frames; all instrumentation deltas were zero. Goods and Aux
rows were also visually checked after ordinary inspector scrolling. Original
inputs retained their bytes, modes and timestamps. Human/OS-input acceptance
and isolated native fire/zero-staff scenarios were not run; technical World
tests cover actual fire and zero staffing. Original reproduction is unproved.

## Food processing (AGRI-MAC09)

Select **Q Food processing (34)** / `--food-processing` for explicit
Rule34/policy3/schema50. The [contract](original-economy/agriculture.md#food-processing-agri-mac09)
uses one Food account for seven actual ingredients and grade-tagged Dinners28.
Test paid5×5 Mill/2×2 Shop footprints, source prices/staff, permanent parent
Market binding, four distinct-input recipes, one-time debits and actual work,
full capacities, zero staffing, pause/fire, loaded road cuts/returns, shared raw
and meal targeting, sole House consumption and strict causal receipt epochs.

```sh
ctest --test-dir build --output-on-failure -R 'food-processing|seasonal-agriculture|physical-food-growers|irrigation-productivity'
./build/openemperor-food-processing-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --output "$PWD/.local/agri-mac09/paid-new" --ticks 12000
./build/openemperor-food-processing-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --replay "$PWD/.local/agri-mac09/paid-new" \
  --output "$PWD/.local/agri-mac09/replay-new" --ticks 12000
```

Use fresh output directories. The registered `original-food-processing-real`
case launches the creator and replay as separate processes, independently audits
raw JSON conservation/recipe work, all seven actual origins and four consumed
meal grades, genuine loaded-route cuts, paid repair and the full12k tick stream.
Each child retains its600-second bound and the case1260 seconds. Original input
bytes, modes and timestamps must remain unchanged. The fixed-size first-input,
first-completion and per-grade Shop/House receipts must reject backdating,
wrong-grade first consumption and contradictory previous quality. Recovery and
cross-generation target protection are part of the Save test.

The normal UI presentation test covers paid pointer placement, menu/CLI
separation, recipe button/key agreement, actual loaded carrier picking and
F5/F9 during work/cargo/House consumption. Native Cocoa/Metal acceptance uses
`openemperor-food-processing-view-acceptance` with an exact schema50 checkpoint,
fresh private output and a declared phase; inspect its screenshots and pure
frame counters. Scripted SDL and native delivery remain separate evidence;
OS-pointer/human play acceptance and Original reproduction are not established.
Full fresh Debug/Release/ASan+UBSan, alpha endurance/session checks, historical
Rules24–33 byte comparison and all74 unchanged core observations remain required.

The native arm64 validation passed all 409 registered cases in each fresh Debug,
Release and ASan+UBSan build, without skips. The alpha matrix passed with real
Original inputs: 100,000 deterministic ticks and 12 JSON roundtrips per build,
3,000-frame render stress in Debug and sanitizers, and 100 menu/session cycles.
The paid 12,000-tick creator and independent replay matched all 11 checkpoints
and the complete trace; all seven ingredients reached the Mill and all four
meal grades reached actual House consumption. Historical comparison preserved
158 artifacts including 79 paid Rules24–33 saves byte-for-byte; all 74 core
observations and the public report matched in every build configuration.
Seven Cocoa/Metal checkpoint cases produced 28 inspected captures and 84 pure
frames with zero instrumentation deltas. Human/OS-input acceptance and separate
native fire/zero-staff scenarios were not run; technical World tests cover
natural fire and actual zero staffing. Original reproduction remains unproved.

## Irrigation productivity (AGRI-MAC08)

Select **X Irrigation yields (33)** or `--irrigation-productivity` for explicit
Rule33/policy3/schema49, marker `authored-irrigation-productivity-v1`, revision1.
The [contract](original-economy/agriculture.md#irrigation-productivity-agri-mac08)
separates actual base-work ticks from earned quarter bonuses and physical
harvest/return. Historical generations and source assets remain exact.

```sh
cmake -S . -B .local/agri-mac08/build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT=/absolute/path/to/your/game-data
cmake --build .local/agri-mac08/build-release --parallel 2
ctest --test-dir .local/agri-mac08/build-release --output-on-failure \
  -R 'irrigation-productivity|seasonal-agriculture|physical-food-growers|irrigation'
./.local/agri-mac08/build-release/openemperor-irrigation-productivity-acceptance \
  --data /absolute/path/to/your/game-data --map Cities/Chengdu.map \
  --output .local/agri-mac08/creator --ticks 24000
./.local/agri-mac08/build-release/openemperor-irrigation-productivity-acceptance \
  --data /absolute/path/to/your/game-data --map Cities/Chengdu.map \
  --output .local/agri-mac08/replay --replay .local/agri-mac08/creator
```

Use fresh output paths. The registered `original-irrigation-productivity-real`
case independently creates and replays24,000 actual ticks per process. Each
child retains its600-second bound; outer1260 covers both children and source,
JSON and streamed-tick verification. Its sanitizer run is serial, as are the
existing long paid multi-field and seasonal cases. The Python checker verifies
all nine actual crop types, every pre/post tick wet/base/bonus/cap delta, actual
staffing, physical cargo/returns, first readiness, seasonal expiry, all raw
checkpoints, paid fire recovery and phase-delayed network restart. It uses
**pre-tick** water, since phase27 and fire publish later in the existing tick.
Wet masks/providers and a second clock cannot enter the saved work authority.

The World tests cover matched paid dry/wet fields, all nine real return paths,
carry3 through dry/pause/year boundaries, a clipped fourth wet bonus at79,
unchanged five-tick Food harvest work, overlapping providers, actual zero
staffing, exact radius5/6, full Food bins/cart return reservations and blocked
loaded Grower repair. A natural Pump fire loses supply; a paid Watch must earn
an actual Inspector extinguish arrival before the next source water phase.
Save/Recovery cases cover wet/dry/reconnect, ready and Food/Hemp/material cargo,
uint64/counter/identity/epoch mutations, duplicate keys, impossible pre-Pump or
never-paid-ditch wet history, exact continuation and protected historical32
writes. Coherent hostile controls also move all nine Ready epochs before
possible water and mutate all four material witness types, including frozen
same-epoch base/loss drift. Presentation/CLI cases cover X, conflicts with historical selectors,
normal cached inspectors, scrolling, actual cargo picking and F5/F9/Step.
An actual Food return on a Road covers walker-owner inspection precedence;
Road and Ditch inspection cannot hide the selected worker's real cargo.

The unchanged Normal-model Chengdu creator and separate replay in
`.local/agri-mac08/{paid-02,replay-02}` passed24,000 ticks. All nine first ready
cycles used **64 wet base-work ticks versus80 dry**, with actual physical
source returns in both cohorts. The water system supplied23 paid ditch cells.
A real Pump fire at2000 was extinguished by actual Inspector arrival2010 after
paid Watch/road construction; refill occurred at2017. A loaded-state cut at6051
and paid reconnect6150 resumed supply at6199. Operation off6350/restart6400
waited until6403. Funds stayed at least6,686; the final paid city used29 bodies
and30 movement channels. No inventory, residents, model edits, increased
portions or source-admission shortcuts were used.

Terminal wet/dry source returns were Wheat67/61, Millet22/20, Rice19/21,
Cabbage30/30, Soy25/27, Hemp147/119 and each plantation40/40. Shared Farm target
selection and finite downstream bins can redistribute actual output; the
proof requires increased earned increments on the same fully staffed base-work
ticks and genuine returns, rather than universal terminal stock dominance.
The independent raw/stream audit passed80 checkpoints and48,000 paired trace
ticks. Both canonical endpoints reproduced exactly in the separate process:
dry `ca7b38ffd2df05e51a1b9fc4d7a70f566e3d76973a8d386895312a0e4efa0c92`,
wet `a11bbc8dfebe73f8b640c9371406f332d26a08570c36e02fdb7b7d229cde4b81`.
The full47.8MB paired tick stream is byte-identical before/after readiness
witness strengthening (SHA256 `614a4b1c2ec54016362b4e484e729cc73b5904571b6627502ae320d322166d08`).
Original bytes, modes and mtimes stayed unchanged. This finite result does not
claim universal throughput, uninterrupted fire coverage, profit or Original
runtime irrigation/yield parity. Human playtest follows MAC14.

The frozen fresh Release executable was also checked independently with Cocoa
and Metal against12 tightened schema49 checkpoints. All108 crop-inspector
cases, actual Pump/overlay states, F5/F9 and Step replay passed. There were153
pure observations/459 paused frames with every forbidden-work counter zero.
Food and Hemp marker pixel-picking passed on this actual paid layout, including
a loaded Food Grower on a Road during Pump fire. Bound plantation cargo remained
visible through the ordinary plant/source inspector; existing plantation-role
marker picking is explicitly `NOT_RUN`, not implied by that inspector.
The cut retained one supplied upstream ditch while all nine crop recipients
were actually dry. A real next work tick changed Lacquer base3→4, wet3→4,
bonus0→1, growth3→5 and carry3→0, with exact reload continuation.

Twenty-three individual final PNGs were opened, covering all nine types,
provider/fire/recovery, dry cut, cargo and overlays. Normal inspector wheel
scrolling exposes longer details;1440×1000 captures are readable and900×600
scrolling has separate presentation coverage. All861 frozen code/test/resource
files matched their recorded hashes. Fifteen selected native inputs and the
exact Release executable retained their bytes, modes and mtimes. The summary is
`.local/agri-mac08/view-verified-metal-summary-01.json`. Source/model/map inputs
and generated saves remain private under ignored `.local/`. Native OS-pointer
delivery and human acceptance are `NOT_RUN`; no Original parity is claimed.

Final fresh native arm64 validation on2026-11-21 is **PASS/full_data** in
`.local/agri-mac08/alpha-verified-check.json`: **401/401 Debug,401/401 Release
and401/401 ASan+UBSan**, zero failures/skips (157.606s,135.182s,2137.867s).
All three configurations complete100,000 deterministic endurance ticks with12
real JSON roundtrips each;3,000-frame Debug and sanitizer render checks have
zero decode/upload/tick deltas. All100 menu/session lifecycles and resource,
save/resume and input checks pass. Total pipeline walltime was4421.043s.
Debug and sanitizer retain assertions with the isolated `-g1 -O1` toolchain;
macOS LeakSanitizer is disabled and owned texture counters are checked
separately. Packaging was not requested. The15 separately guarded Original
files retain bytes/mode/mtime; the runner's own configured input checks pass.

Fresh Debug paid-save comparison against Git-verified merged MAC07
`9c456bd91bf40ea278e6a6995974be20b52c69ed` passes **138/138 byte-identical
artifacts /69 paid saves** for Rules24–32, including actual ready/work/cargo,
season boundaries, pause/return and exact restore. The preserved baseline
matches851 Git-source files and17 original archives; final current861 sources
and17 Debug archives remain unchanged around the probe. Fresh Debug, Release
and Sanitizer core comparisons each pass **74/74**, with public reports
literally equal to the maintained JSON:46 parity,18 corrected bugs,6 unverified
and4 unsupported. All historical numerical cases/classifications equal merged
main; only reviewed source/API fingerprints change. Reports are in
`.local/agri-mac08/run-01/historical-final-debug/` and
`core-parity-verified-{debug,release,sanitize}/`. These checks establish their
stated compatibility scope, independently of Original runtime or human parity.

## Seasonal Agriculture (AGRI-MAC07)

Select explicit **Rule32/policy3/schema48** with **Z Seasons (32)** or
`--seasonal-agriculture`. The [Agriculture contract](original-economy/agriculture.md#seasonal-agriculture-agri-mac07)
defines all nine windows, real Food harvest work, partial-cycle loss, ready
expiry and Hemp's physical worker. The calendar derives from the sole saved
completed World tick; cargo and inventory have no seasonal expiry.

```sh
cmake -S . -B .local/agri-mac07/build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT="$PWD/.local/gog-extracted/app"
cmake --build .local/agri-mac07/build-release --parallel 4
ctest --test-dir .local/agri-mac07/build-release --output-on-failure \
  -R 'seasonal-agriculture'
.local/agri-mac07/build-release/openemperor-seasonal-agriculture-acceptance \
  --data "$PWD/.local/gog-extracted/app" --map Cities/Chengdu.map \
  --output "$PWD/.local/agri-mac07/paid-city-fresh" --ticks 80000
.local/agri-mac07/build-release/openemperor-seasonal-agriculture-acceptance \
  --data "$PWD/.local/gog-extracted/app" --map Cities/Chengdu.map \
  --output "$PWD/.local/agri-mac07/replay-fresh" \
  --replay "$PWD/.local/agri-mac07/paid-city-fresh/seed.save.json" \
  --expected "$PWD/.local/agri-mac07/paid-city-fresh/final.save.json"
```

Destinations must be fresh ignored children of `.local/agri-mac07`, disjoint
from supplied data and explicit replay inputs. The creator buys its city with
ordinary World commands. Reports distinguish earned growth, readiness, actual
harvest/pickup, returned cargo, Warehouse/Market arrivals and House consumption.
The separate process must reproduce its final canonical save exactly. The
80,000-tick supplied-model scenario includes genuine startup and at least five
consecutive complete mixed years afterwards; it does not require immediate
high-tier households. Every annual delta, physical source return and actual
current-row luxury debit is checked independently. Both children retain a
600-second deadline; CTest allows1260 seconds for their pair and verification.
The sanitizer case runs serially to preserve that CPU budget.

World tests use independent literal masks for all nine crops, paid mixed-city
production over60,000 ticks, five later complete years of real receipts and
Food consumption, winter scarcity, staggered fields and the exact first/last
eligible ticks. They cover pending ready crops, expiry, pause/fire/staff/access,
full sources, begun-edge drainage, repair and retained loaded cargo. Save tests
exercise all worker phases, physical carts, boundary/year roundtrips, Recovery,
12,000-tick continuation, hostile ready epochs/harvest clocks and atomic target
protection. Old generations must refuse appended seasonal DTO authority.

Presentation tests use the ordinary Z menu and actual paid construction,
normal cached all-nine inspectors, real Food/Hemp marker selection, F5/F9 and
paused frame purity. These scripted checks remain distinct from native Metal,
native OS pointer delivery and unassisted human acceptance.

The unchanged supplied-model Chengdu creator and separate replay completed
80,000 ticks with canonical final SHA-256
`a74e055816e84df379f7e93a8f731a0753149a1bab806308521d2688996801b4`.
The actual city uses55 paid bodies/56 channels and237 residents. Its minimum
Funds were689 and final Funds4,158; this is a finite positive-balance result,
not a profit or universal city-reliability claim. The80,000-tick duration
includes measured startup; years3–8 are six consecutive complete mixed years.
Each has actual returns from all nine contributors and actual current-row
Tea/Silk/Lacquerware consumption. No inventory, residents, yield, needs or
resource limits were changed to obtain the result.

| Contributor | Actual source returns |
|---|---:|
| Wheat |125|
| Millet |90|
| Rice |30|
| Cabbage |111|
| Soy → Bean Curd |149|
| Hemp |579|
| Tea |338|
| Lacquer |200|
| Mulberry |196|

Actual luxury debits are Tea303, Silk155 and Lacquerware121; material Warehouse
arrivals are579/338/200/196. The four-house plan uses three Common10 consumers
and one Elite15, two physically staffed Hemp sources and two paid Tea Bushes
on the same existing shed/channel. Its ordinary staged operation commands
start water/market access before the Farm, then continuous fishing, Hemp and
later chains only as real population covers the complete model labor. The
copied240-tick geometry probe grants nothing to the real tick0/population0
seed. All issued commands are independently repeated after restore.

Creator/replay reports and all34 exact checkpoints are under
`.local/agri-mac07/{paid-14,replay-14}/`. Independent Python checks validate
annual deltas/current-row events, sole Food balances and separate Hemp/plant
work, picked cargo and accepted-return equations. Stored goods and loaded
cargo survive seasonal boundaries; only unpicked field readiness expires.

The frozen isolated source-model test also passed under ASan+UBSan in
798.80 seconds for its complete creator/replay pair. Each child retained its
600-second deadline. The sanitized creator's canonical final SHA is identical
to the Debug creator above; the separate sanitized replay independently passed
the same exact endpoint, annual and accounting assertions. This preliminary
case is recorded in `.local/agri-mac07/run-01/dev-sanitize-real-80k.log` and
`.local/agri-mac07/positive-replay-_fh2ay6f/`; fresh full-matrix evidence is
reported separately below.

All three fresh primary core comparisons passed74/74 with literal-equal
public results and unchanged46 parity/18 corrected_bug/6 unverified/4 unsupported
classifications. Reports are in
`.local/agri-mac07/run-01/core-parity-verified-{debug,release,sanitize}/`.
The fresh Debug historical probe against Git-verified merged MAC06
`58a07238df08b4c3b5a38bbe8326a9e1a302e8fd` produced108/108 byte-identical
artifacts across54 paid Rules24–31 cases, including12 Rule31 worker/cargo/
cancellation checkpoints. All693 baseline archive files,689 corresponding old
code hashes and17 retained baseline archives were independently checked.
Evidence is `.local/agri-mac07/run-01/historical-final-debug/report.json`.

The frozen Release executable passed six scripted Cocoa/Metal runs: five
successful paid-14 Food/ready/boundary/Hemp/plantation checkpoints plus the
preserved paid-01 Tea-ready expiry. Each uses regular Z and all nine ordinary
inspectors, exact F5/F9/Step continuation and pure frames. Across59 observations/
177 paused frames every instrumented forbidden-work counter stayed0. Twenty
individual key PNGs were opened, including all nine species. The paid-14
boundary8975→8976 changes Cabbage growing true→false with progress/waste/expiry
already0; the additional paid-01 checkpoint actually changes Tea ready80→0,
expired0→1 at8976. No fabricated checkpoint or expiry claim is used.

Food marker pixel selection passed. The actual Hemp checkpoint remains
`OCCLUDED_OR_UNAVAILABLE` at1×/2×/4×; ordinary paid-source selection visibly
shows its real cargo1/1. Existing plantation marker selection is
`NOT_RUN_EXISTING_PLANTATION_ROLE`; bound-source inspection shows its actual
Tea cargo. Original inputs, six protected saves and the frozen executable
retained bytes/size/mode/mtime. Evidence is
`.local/agri-mac07/view-verified-metal-summary-01.json` and
`view-verified-metal-{food,ready,boundary,hemp,plantation,expiry}-01/`.
Native OS pointer delivery and human acceptance remain **NOT_RUN**.

Final fresh `tools/alpha_check.py` result is **PASS/full_data**:
`.local/agri-mac07/alpha-verified-check.json`. Native arm64 Debug, Release and
ASan+UBSan each completed **394/394 tests with zero failures and zero skips**
(147.893s /124.587s /1815.746s). All three100,000-tick deterministic
JSON-roundtrip endurance runs,3,000 renderframes,100 menu/session lifecycles,
resource lifetime checks and configured Original-data checks passed. Debug and
sanitizer retain assertions with the isolated `-g1 -O1` toolchain. macOS
LeakSanitizer remains disabled; project texture/resource counters are checked
separately. Packaging was not requested.

The851-file code/test/resource manifest stayed byteexact throughout the full
matrix and independent comparisons. The15 separately monitored supplied
Original files retained bytes, permissions and modification times; the runner's
own nine-file Original-data check also passed. See
`.local/agri-mac07/run-01/final-source-manifest.json` and
`input-guard-final.json`. These are technical/scripted results, with native
OS pointer and human acceptance still separate.

For native Cocoa/Metal inspection of an earned seasonal checkpoint:

```sh
.local/agri-mac07/build-release/openemperor-seasonal-agriculture-view-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --resources "$PWD/.local/agri-mac07/build-release/resources" \
  --input "$PWD/.local/agri-mac07/paid-city-fresh/grower-loaded.save.json" \
  --output "$PWD/.local/agri-mac07/view-loaded-fresh" \
  --renderer metal --phase food-loaded
```

Other creator checkpoints are `crop-ready.save.json`,
`hemp-grower-loaded.save.json`, `plantation-grower-loaded.save.json` and
`slot-11-before.save.json`; use phases `ready`, `hemp-loaded`, `plant-loaded`
and `boundary` respectively. Software checks use `--renderer software` with
SDL dummy. The script stops on native input/focus takeover. It verifies all
nine ordinary inspectors, exact F5/F9/Step continuation and paused frame
purity, then records marker visibility separately. Existing painter occlusion
can make the supplied Hemp marker unavailable at1×/2×/4×; ordinary source
selection still exposes the real carried portion. Clear-scene Hemp pixel
selection remains required in the synthetic presentation test. Do not report
an occluded actor as a successful native marker pick.

## Physical Food Growers (AGRI-MAC06)

Use explicit **Rule31/policy3/schema47** (`E Physical Growers` or
`--physical-food-growers`). The [Agriculture contract](original-economy/agriculture.md#physical-food-growers-agri-mac06)
defines real field work, carried harvest, reserved Farm return and sole Food
authority. Historical Rule30's direct-credit adapter remains exact.

```sh
cmake -S . -B .local/agri-mac06/build-release -DCMAKE_BUILD_TYPE=Release \
  -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT="$PWD/.local/gog-extracted/app"
cmake --build .local/agri-mac06/build-release --parallel 4
ctest --test-dir .local/agri-mac06/build-release --output-on-failure \
  -R 'physical-food-growers'
.local/agri-mac06/build-release/openemperor-physical-food-growers-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --map Cities/Chengdu.map \
  --output "$PWD/.local/agri-mac06/paid-city-fresh" --ticks 14000
.local/agri-mac06/build-release/openemperor-physical-food-growers-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --map Cities/Chengdu.map \
  --output "$PWD/.local/agri-mac06/replay-fresh" \
  --replay "$PWD/.local/agri-mac06/paid-city-fresh/seed.save.json" \
  --expected "$PWD/.local/agri-mac06/paid-city-fresh/final.save.json"
```

Output must be a fresh ignored child of `.local/agri-mac06`, disjoint from
Original files and explicit replay inputs. The actual source-model creator buys
its city through World commands, records source prices/debits, runs at least
12,000 ticks and independently records every crop's outward/wait/work/carried
return/accepted Farm receipt and later Market/House receipt/consumption. A
separate process restores the exact seed and must reproduce the creator's final
canonical save. Reports distinguish optional paid joint infrastructure from
actual Fish/Meat/material returns; a building alone proves no production.

World tests cover all five physical chains, one worker rotating three crops,
five Farms alongside Fish/Meat/plantations, one-unit labor, finite headroom,
partial work cancellation, staffing/fire/access gates, future land cuts,
begun-edge preservation, repair and retained loaded return. Save tests cover
every actor phase, physical carts, Recovery, twelve-thousand-tick continuation,
hostile identities/crop/work/chronology/routes/conservation, atomic-write failure
and historical writer protection. SDL tests exercise ordinary menu E, Farm/field
inspectors, visible worker picking, F5/F9 and paused frame purity. These are
scripted checks; human play and native OS pointer acceptance remain separate.

The supplied-model Chengdu creator and a separate process each completed
20,000 ticks using the frozen Rule31 implementation. Both final canonical saves
have SHA-256 `942be7dcee141847529a20b00b72595f836f03d83039a7b572f3a24a0e23e898`.
The single Farm rotated all five crops, earned9,760 actual work units, and
spawned/retired122 distinct workers. Its full22-person staffing held for19,721
ticks; the city ended with88 residents,19 paid bodies and26 channels.

| Food | Actual Farm/Quay/Tent returns | Actual House consumption |
|---|---:|---:|
| Wheat | 24 | 24 |
| Millet | 25 | 25 |
| Rice | 25 | 24 |
| Cabbage | 24 | 24 |
| Bean Curd | 24 | 17 |
| Fish | 88 | 70 |
| Meat | 34 | 7 |

The same city recorded eight actual plantation returns. Crop harvest122 equals
Farm returns122 plus zero live Grower cargo; all Food origin244 equals held52
plus one actual Rice cart portion plus consumed191. Work, harvest, carrying,
source receipts, subsequent Food arrivals and House meals were independently
observed; stock/population injection was absent. The creator and replay reports
are `.local/agri-mac06/final-chengdu-creator-02/report.json` and
`.local/agri-mac06/final-chengdu-replay-02/report.json`. The registered supplied-
model test separately earns and replays14,000 ticks, verifies actual joint
Fish/Meat/plantation returns and rejects output reuse, wrong schema, unsafe maps
and a map-mismatched replay without altering supplied inputs.

The frozen-code Rules24–30 comparison produced **84/84 byte-identical** files
(42 canonical JSON saves and42 canonical states), against Git-verified merged
MAC05 source at `29f29deeafe1692ef7a976cac7111914342ed056`. It includes active
Food/boat/Grower cargo, Rule30 partial work and three-crop consumption; none
acquired Rule31 worker authority. Evidence is
`.local/agri-mac06/run-01/historical-final4-byte-equality.json`.

Hostile controls include swapped older receipt lifetime IDs, coherent impossible
spawn/retirement counts, overflowing cart arithmetic, and a coherent forged
four-harvest history requiring376 physical ticks in a375-tick Farm. Both JSON
restore and DTO publication reject these histories; existing targets and live
Worlds remain unchanged. The supplied-data375-tick control is additionally in
`.local/agri-mac06/hostile-source-timeline-01/report.json`.

For a native Cocoa/Metal check of an earned checkpoint:

```sh
.local/agri-mac06/build-release/openemperor-physical-food-growers-view-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --resources "$PWD/.local/agri-mac06/build-release/resources" \
  --input "$PWD/.local/agri-mac06/paid-city-fresh/grower-loaded.save.json" \
  --output "$PWD/.local/agri-mac06/view-loaded-fresh" \
  --renderer metal --phase loaded
```

Match `--phase outward|waiting|working|loaded` to its corresponding creator
checkpoint. Use `--renderer software` for hidden SDL dummy-driver checks.
Native input/focus takeover stops the Metal script immediately. Inputs remain
read-only; F5 writes a separate private target before exact F9/Step replay.

All four phases passed with both renderers against the20,000-tick creator's
checkpoints: outward281, waiting285, working298 and loaded370. Each produced
seven inspected PNGs: Farm/field at1×/2×/4× and actual Grower selection at1×.
All56 real PNGs were opened; the56 frame groups cover168 paused frames.
The two larger-zoom Grower views were honestly recorded as occluded/unavailable,
with no screenshots or visibility claim for them. Native Metal used Cocoa;
software used SDL dummy. Every phase retained exact F5/F9/Step/pause state,
selected the actual worker through submitted pixels at1× and recorded all12
forbidden frame-work counters as zero. Reports/screenshots are in
`.local/agri-mac06/view-verified-{software|metal}-{outward|waiting|working|loaded}-01/`.
Native OS pointer and human acceptance remain **NOT_RUN**; this is scripted
native rendering/input-handler evidence. Grower artwork remains a labelled
authored fallback, not Original Actor26 animation parity.

The initial fresh full pipeline completed387/387 Debug and387/387 Release
cases, then ASan exposed a real next-edge read beyond a restored one-cell
Waiting/Working Grower route. The production position query now returns that
validated actual Field cell directly. Regression checks call it before save
and after fresh restore; sanitized Presentation/World/Save then passed3/3.
The first full report remains `.local/agri-mac06/alpha-check.json`.

That run also exhausted the older Rule30 integration's unchanged240-second
child limit under eight concurrent tests. The identical isolated test passed
its creator and independent14,000-tick replay in400.658 seconds total, with no
input changes. Only that case uses CTest `RUN_SERIAL` in sanitizer builds;
its240-second child limits,600-second case limit,14,000 ticks and assertions
remain unchanged. Final verification uses entirely new build/report paths.

Final full pipeline: `.local/agri-mac06/alpha-verified-check.json` is
**PASS/full_data**, with fresh native arm64 Debug, Release and ASan+UBSan
builds under `alpha-verified-{debug,release,sanitize}`. Each completed
**387/387 tests with zero failures and zero skips** (124.814s /99.135s /
987.979s). The100,000-tick deterministic JSON-roundtrip endurance, render stress,
session lifecycles and Original-data checks also passed. Debug and sanitizer
used assertion-enabled `-g1 -O1`; macOS LeakSanitizer remains disabled, with
project texture/resource lifetime checks reported separately.

All three fresh primary core comparisons passed74/74 with unchanged
46 parity /18 corrected_bug /6 unverified /4 unsupported classifications;
reports are in `.local/agri-mac06/run-01/core-parity-verified-{debug,release,sanitize}/`.
The corrected817-file code/test manifest remained byteexact throughout validation.
All15 monitored supplied files retained bytes, permissions and modification
times; see `.local/agri-mac06/run-01/input-guard-final.json`.

## Multi-field Agriculture (AGRI-MAC05)

Use explicit **Rule30/policy3/schema46** (`C Multi-field Agriculture` or
`--multi-field-agriculture`). Historical Rule29 retains its one-field contract.
The maintained [Agriculture contract](original-economy/agriculture.md#multi-field-agriculture-agri-mac05)
defines shared labor, per-field history and the unchanged sole seven-kind ledger.

```sh
cmake -S . -B .local/agri-mac05/build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT="$PWD/.local/gog-extracted/app"
cmake --build .local/agri-mac05/build-release --parallel 4
ctest --test-dir .local/agri-mac05/build-release --output-on-failure \
  -R 'multi-field-agriculture'
.local/agri-mac05/build-release/openemperor-multi-field-agriculture-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --output "$PWD/.local/agri-mac05/paid-city-fresh" --ticks 14000
```

Output must be a fresh ignored child of `.local/agri-mac05`, disjoint from the
read-only source installation. The supplied Xia/Normal scene uses the unchanged
model and actual paid Farm/field/road/House/service commands. Natural immigration
and assigned workers earn all work. A passing report requires at least three
crop kinds whose sole harvested source is the same Farm, actual source departures,
accepted Market/House receipts and House consumption over12,000+ real ticks.
It checks both per-kind Food and physical transfer equations, independently
restored continuation, multiple field phases, real loaded-courier edges and
Recovery. Exit2/PARTIAL is a failed positive acceptance, never a substitute.

Repeat the creator in a separate process with explicitly supplied files:

```sh
.local/agri-mac05/build-release/openemperor-multi-field-agriculture-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --output "$PWD/.local/agri-mac05/replay-fresh" \
  --replay "$PWD/.local/agri-mac05/paid-city-fresh/seed.save.json" \
  --expected "$PWD/.local/agri-mac05/paid-city-fresh/final.save.json"
```

Registered World/Save tests cover all five crop variations, multiple Farms,
per-tick shared quota/fairness, independent field/Farm pause, full inventory,
real workforce competition and natural Farm fire, loaded route cuts, supply
starvation/repair, strict cursor/parent/age/suffix-work bounds, hostile/duplicate
JSON, exact save/recovery and12,000 restored ticks. Historical writers must
preserve both valid and damaged schema46 targets. Presentation tests drive
normal menu/button/keyboard handlers, explicit Farm binding, eight-field panel
scrolling, real field operation controls, per-field growth, F5/F9 and paused
frame purity using synthetic data and scripted SDL. They do not prove native
Metal or unassisted human acceptance. Original source bytes must remain intact.

The supplied-model14,000-tick Xia/Normal run earns four fields at one paid
Farm with22 actual workers. Each receives3,215 shared work units, producing40
portions and retaining15/80 progress; total work12,860 stays within the Farm's
real staffed opportunities. Wheat, Cabbage and BeanCurd have no other Farm
harvest origin. At the endpoint their equations are respectively
`40 = 0 held + 2 cargo + 38 consumed`, `40 = 2 + 2 + 36`, and
`40 = 4 + 2 + 34`. Millet's citywide equation is `203 = 4 + 3 + 196`.
No Fish/Meat origin is earned by this particular city. All actual departures
also equal receipts plus returns plus remaining cargo. Independent-process
creator/replay endpoints are byte-identical. The studied Farm's own loaded
cart checkpoint is tick517; independent-progress checkpoint is203. Private
creator/replay evidence is under `.local/agri-mac05/positive-replay-a_hny_zs/`.

For scripted source-backed rendering, build the excluded view helper and use
that explicitly earned Food-cargo checkpoint:

```sh
cmake --build .local/agri-mac05/build-release --parallel 4 --target \
  openemperor-multi-field-agriculture-view-acceptance
.local/agri-mac05/build-release/openemperor-multi-field-agriculture-view-acceptance \
  --data "$PWD/.local/gog-extracted/app" --resources "$PWD/resources" \
  --input "$PWD/.local/agri-mac05/paid-city-fresh/mid-cargo.save.json" \
  --output "$PWD/.local/agri-mac05/view-fresh" --renderer metal
```

`--renderer software` uses a hidden dummy window; `metal` requires actual
macOS Cocoa/Metal and stops on observed native user input/focus takeover.
The helper verifies Farm/field picking and actual inspector work, F5/F9,
Step/reload and paused1x/2x/4x frames against complete immutable state. Frame
I/O, asset decode/upload, navigation, commands, ticks and tracked snapshot work
must stay zero. Open every capture used for visual claims. Native OS pointer
input and unassisted human acceptance remain separate. At900×600 the inherited
toolbar leaves only one detail row: Rule30 scrolls by text rows and omits the
unsupported demolition footer, preserving fixed operation controls and access
to all eight fields. Larger windows show more of the same bounded document.

The final source-backed software/dummy and native Cocoa/Metal runs both pass
at tick517. Each retains six opened Farm/field1x/2x/4x PNGs under
`.local/agri-mac05/view-software-final/` and `view-metal-final/`. Farm1's Millet
field2 has harvested1 with progress0; selected Wheat field3 and its two peers
are79/80. Farm1's own courier1 carries Millet1 toward Market13 with begun-edge
progress1. F5/F9, Step/reload and pause/resume preserve the exact schema46 World;
all twelve tracked counters remain zero during pure paused frames. Source
pixels become soft at4x and tall artwork can leave the viewport; this is no
Original animation or whole-scene parity claim. Native OS input and human
acceptance are NOT_RUN.

Final fresh native arm64 CTest matrix: **380/380 Debug,380/380 Release and
380/380 ASan+UBSan**, with Original data configured and no skipped cases.
The separate core comparison passes74/74 in all three configurations. The
first full run retained five obsolete unknown-Rule30 expectations; those tests
now explicitly verify30 and continue refusing31/999, preserving every historical
term/default. The first report remains `.local/agri-mac05/alpha-check-01.json`.
The final historical probe against matching libraries preserves35 saveJSON and
35 canonical states byte for byte relative to merged `cda60b20`.

The final full `tools/alpha_check.py` report is
`.local/agri-mac05/alpha-verified-check.json` (**PASS/full_data**), built in fresh
`alpha-verified-debug`, `alpha-verified-release` and `alpha-verified-sanitize`
directories. Every configuration also completes100,000 deterministic generic
endurance ticks and12 real JSON roundtrips. Debug and Sanitizer each complete
3,000 render-stress frames with unavailable loaded source files, zero decode/
upload/order rebuild work and no simulation ticks. All100 session lifecycles
close their owned texture counters; the9 additional Original-file guards pass.
The separate15-file byte/mode/mtime guard remains unchanged. The generic
endurance is distinct from Rule30's earned14,000-tick supplied-model replay.

## High-tier luxury consumption (AGRI-MAC04)

This check uses the unchanged supplied Normal House model and paid
**Rule29/policy3/schema45** gameplay. Existing authored lower-House tests remain
separate controls. Tea first needs Common10, Silk Elite14, and the
Bronzeware/Lacquerware alternative Elite15. Warehouse arrivals alone do not
establish any House consumption.

```sh
cmake -S . -B .local/agri-mac04/build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT="$PWD/.local/gog-extracted/app"
cmake --build .local/agri-mac04/build-release --parallel 4 --target \
  openemperor-luxury-progression-acceptance \
  openemperor-luxury-progression-view-acceptance
.local/agri-mac04/build-release/openemperor-luxury-progression-acceptance \
  --data "$PWD/.local/gog-extracted/app" \
  --output "$PWD/.local/agri-mac04/paid-city-fresh" \
  --ticks 30000 --hold 20400
```

Use a configured build and the actual read-only installation. Output must be a
fresh child of `.local/agri-mac04`, disjoint from Original data. The finite Xia
recipe buys roads, bodies and attached plants/fields with normal funds,
workforce and placement checks. It changes no source model or gameplay rule.
`report.json` and `commands.json` retain current/next House needs, physical
routes and commitments, actual transitions and per-good dispatch, arrival and
consumption events. Production, held stock, real cargo and consumed units are
checked independently. Exit2 means **PARTIAL**, with the first actual gate and
the terminal House matrices; it must not be reported as positive acceptance.

The creator restores an independent World from its exact paid seed and compares
complete state throughout continuation. Checkpoints perform canonical JSON
roundtrips; final hostile controls preserve the existing save, and Recovery
must restore the same schema45 World. An explicitly supplied `--input` plus
`--expected` repeats the creator continuation in a separate process. No personal
save directory is searched.

For actual F5/F9, paused Step/reload, House Goods inspection and1x/2x/4x
captures, use an earned `mid-cargo.save.json` from that run:

```sh
.local/agri-mac04/build-release/openemperor-luxury-progression-view-acceptance \
  --data "$PWD/.local/gog-extracted/app" --resources "$PWD/resources" \
  --input "$PWD/.local/agri-mac04/paid-city-fresh/mid-cargo.save.json" \
  --output "$PWD/.local/agri-mac04/view-fresh" --renderer software
```

The optional `--renderer metal` opens a native window and verifies the actual
Metal renderer. Both modes drive scripted production SDL handlers; native OS
mouse delivery and unassisted human acceptance remain separate. Any observed
user input stops the native script. Open all generated PNGs before making
visual claims. Pure paused frames must perform zero tracked I/O, decode/upload,
route, command or tick work and preserve the complete World.

The registered `original-luxury-progression-real` check earns all three goods
within6,000 real ticks and runs an independent process from moving luxury cargo
to the creator endpoint. It requires ordered plantation-return/processor-debit/
Warehouse/Market/House/consumption witnesses, actual paid command receipts,
per-good conservation, meaningful hostile controls and canonical save equality.
`original-luxury-progression-cli-guards` additionally covers14 argument, path,
publication and supplied-source replay refusals. Without Original data it runs
11 independent controls and reports the three source-backed controls NOT_RUN;
the separate positive real-data check returns77 when its inputs are absent.

Measured supplied-model Xia case (Normal, Rule29/schema45):

| Observation | Result |
|---|---|
| Natural occupied House41 sequence | Elite13 at920;14 at3865;15 at4222;16 at4273;17 at4426 |
| First actual luxury consumption | Silk at4120 (Elite14); Tea and Lacquerware at4477 (Elite17) |
| End tick24877 luxury equations | Tea132=81 held+0 cargo+51 consumed; Silk129=77+0+52; Lacquerware128=77+0+51; imports/losses0 |
| Real post-maturity window |20,400 ticks,4477→24877 |
| Target House41 |20,400 Elite17 ticks; minimum22 occupants;0 fires/devolutions;53/400 actual current-need failures |
| Other twelve Houses in that window |51 devolutions;8,090 combined burning House-ticks; per-House durations and need failures retained |
| Window finance | Taxes21,109 minus installed upkeep15,400=+5,709; Funds5,478→11,187; minimum during complete run5,322 |
| Paid resource bounds |62 bodies;46 couriers+12 reserved wildlife channels=58; limits unchanged |
| Exact persistence | Moving cargo at2284, maturity4477 and final24877; canonical roundtrips, independent World continuation, four hostile controls and Recovery |

The finite player plan omits two distant redundant paid school sites to fit the
existing channel budget. A third planned Farm/Field remains unbought because
actual wildlife blocks its footprint; the other two paid Farms supply the city.
The report distinguishes real transient refusals, unresolved purchases and
permanent aborts. No model threshold, actor claim, budget or source-admission
rule is bypassed. These measured shortages/fires are not a claim of uninterrupted
needs or universal citywide fairness. Human acceptance remains NOT_RUN.

| Technical validation | Result |
|---|---|
| Complete Debug / Release / ASan+UBSan suites |374/374 each; zero failures/skips in the final complete runs |
| General-profile alpha endurance |100,000 deterministic ticks and12 real JSON roundtrips per build |
| Alpha render/session stress |3,000 frames each in Debug and sanitizer, zero decode/upload/ticks;100 menu sessions |
| Independent historical core comparison |74/74 each in Debug and Release; existing case observations/classifications unchanged |
| Historical production/resource source identity |347 files byte-identical to merged main0906031; no gameplay or schema change |
| Supplied-data SDL / native Cocoa-Metal | Exact moving-cargo F5/F9, Step/reload and1x/2x/4x House Goods inspection; all final captures opened |
| Supplemental sanitizer View | PASS with zero tracked paused-frame work and no sanitizer diagnostics |
| Original-input protection |15 SHA/size/mode/mtime guards unchanged; alpha additionally verifies its nine used files |

The initial complete sanitizer run passed372/374 and found a use-after-free in
the new QA recipe's workforce-priority loop. Transactional commands replace
World storage, so that loop now retains stable IDs and reacquires copied bodies
before each command. The corrected paid city and independent longplay replay
reproduce the exact canonical endpoint above. All complete suites and the
remaining unchanged alpha-runner components were repeated with fresh visual
output roots; no test deadline or assertion was relaxed. Initial failure reports
remain private, alongside `.local/agri-mac04/alpha-verified-check.json` and the
final creator/replay under `.local/agri-mac04/run-01/`. Debug and sanitizer use
assertion-enabled `-g1 -O1`; macOS LeakSanitizer is disabled as documented above.
Native OS mouse/keyboard delivery, unassisted human play and packaging were not
part of this verification.

## Playable Hunting (AGRI-MAC03)

Select **Y Playable Hunting (rule29)** in the regular menu, or launch:

```sh
build/openemperor --data "$PWD/.local/gog-extracted/app" \
  --sandbox Cities/Chengdu.map --sandbox-rules sandbox-city-v16 \
  --playable-hunting
```

Use the actual supplied installation path. Shift-H selects the paid Hunter's
Tent; ordinary H remains Help. Build Houses, a Well, Ancestor, Market and a
Farm/field first to earn population and workers. A Tent needs a legal2×2 body,
road access and its full source-model staff (Normal15). Click the Tent or a
real Hunter to inspect its live status, routes, target, cargo and seven-kind
inventory. Huntable wildlife uses a labelled authored visual fallback.

For a short manual check, run the city, watch a Hunter walk to an actual animal,
then return carrying Meat. Tent Meat must increase only after return/unload.
Open the Market to see Meat after a courier arrives; open a supplied House and
watch Meat receipts and consumption. Pause the Tent: work/unload stops while
physical cargo is retained. F5 during pursuit, a loaded return or either Food
trip; F9 must restore that same movement/cargo and continue without a second
kill/receipt. Z cycles1x/2x/4x. Try construction using both the toolbar and
Shift-H, including an occupied cell; rejection must leave Funds unchanged.

Run the full native arm64 matrix with fresh destinations:

```sh
python3 tools/alpha_check.py --system-sdl --jobs 2 \
  --build-dir .local/agri-mac03/alpha-debug \
  --release-build-dir .local/agri-mac03/alpha-release \
  --sanitize-build-dir .local/agri-mac03/alpha-sanitize \
  --report .local/agri-mac03/alpha-check.json \
  --data "$PWD/.local/gog-extracted/app"
```

The optional supplied-data acceptance launcher shares the existing paid city
blueprints, production map admission, navigator, capture and exact-save tools:

```sh
cmake --build build --parallel 2 --target openemperor-hunting-native-playtest
build/openemperor-hunting-native-playtest "$PWD/.local/gog-extracted/app" \
  "$PWD/build/OpenEmperor.app/Contents/Resources" Cities/Chengdu.map \
  "$PWD/.local/agri-mac03/actual-data-fresh"
```

It buys a complete city, inherited Farm and Tent through normal commands,
then records actual animal/hunt/cargo/return/unload and Meat Market/House/
consumption witnesses. It modifies no source model, injects no people or stocks
and grants no arrivals. It writes exact schema45 checkpoints during hunting,
loaded Hunter movement and both Food legs, plus three zoom captures. Its
scripted SDL software evidence is distinct from the native Metal application
and from an unassisted human playtest. A bounded planner refusal is not proof a
map cannot support hunting.

Native input diagnostics must record the event before routing as well as the
single `SDL_RenderCoordinatesFromWindow` conversion. Raw `(0,0)` at the SDL
boundary is different from an application coordinate-conversion failure.
Do not infer a DPI/camera offset or manufacture adjusted click positions.
Report native keyboard, mouse construction/picking, status and F5/F9 separately;
when automation cannot supply actual coordinates, use the manual steps above.

`playable-hunting-world` earns all seven foods through paid construction,
normal population/staffing, actual producer work, physical transport and House
consumption. A separate ordinary two-road-component town holds all seven foods
in the same operating Market at once, using source operation controls rather
than stock injection. It covers full footprints, refusal atomicity, exclusive
prey, moving pursuit,60-tick contact,20-tick unload, finite stock, workforce,
pause/fire, route cuts, real depletion/regeneration and12,000-tick replay.
Its strict spawn control depletes a habitat through real hunts, blocks all25
radius3 cells with paid roads and observes1,000 ticks without birth, ID growth
or new Meat; clearing one cell permits exactly one monotone birth. Legal road
movement remains available.

`playable-hunting-save` covers actual pursuit, hunt work, loaded return/unload,
both physical seven-kind delivery legs, exact Recovery rotation/start retention,
12,000-tick continuation, hostile identity/phase/path/cargo/counter/reference
mutations, duplicate JSON keys, atomic-write failure and44/45 isolation.
`playable-hunting-presentation` uses ordinary paid Millet/Fish/Meat production,
actual button coordinates, a selectable procedural canvas Tent, live wildlife
and Hunter picking, real loaded-return F5/F9, actual Meat consumption and seven
Food inspector columns. Correct submitted frames precede sprite picking.
A mismatched mouse Down/Up cancels, the following correct click succeeds,
stale motion cannot replace button coordinates and focus loss cancels the
purchase. Ten unchanged frames perform no authority, I/O or route work.
`playable-hunting-cli` rejects28 invalid/conflicting invocations before data or
SDL startup. The full five-crop/seven-food production acceptance is in the
World/Save tests; the compact UI town keeps Market capacity available.

Supplied-data acceptance on unchanged `Cities/Chengdu.map` uses the actual
Normal source models, compact six-House paid construction and Tent33 at118,43.
Construction costs987 Funds; the Tent requires15 real workers. At tick2029,
four real hunts had removed four animals, four portions had physically unloaded
and reached the Market, four had reached Houses and one Meat plus17 Millet
portions had actually been consumed. Six exact schema45 F5/F9 checkpoints cover
paid-empty0, hunt729, loaded Hunter789, Meat-to-Market879, Meat-to-House975 and
consumption2029. Final1x/2x/4x captures were opened. This is supplied-data
scripted SDL software evidence, independently bounded from native acceptance.

Completion matrix for the final source:

| Check | Result / evidence |
| --- | --- |
| Paid seven-food production and actual House consumption | PASS |
| Seven foods held simultaneously in one Market | PASS, no injected quantities |
| Depletion, exclusive prey, blocked grass/road births and regeneration | PASS |
| Persistence, Recovery, hostile input and12,000-tick replay | PASS |
| Paid SDL controls, canvas roof/actor picking and render purity | PASS |
| Supplied-data Chengdu hunt → return → Market → House → consumption | PASS |
| Complete Debug / Release / ASan+UBSan registered suites | PASS371/371 each, zero failures/skips |
| Native arm64 Metal startup/menu, movement, zoom and F5/F9 | PASS; final strict-spawn continuation checked separately below |
| Native coordinate mouse construction/picking/stock inspector | NOT_VERIFIED: unstable upstream coordinates |
| Unassisted human acceptance | NOT_RUN; manual steps above |
| Original hunting ecology, timing, raw portions and animation parity | Unproved; explicitly AUTHORED successor |

Native input diagnosis observes the raw SDL boundary, not a guessed display
correction. In the first final-task session, one click arrived with Down387,508
but Up1099,563.42; the existing matching-release guard correctly cancelled it.
Another attempt supplied0,566.24 for both events, and a later live-Hunter click
supplied0,0. At native1100×700 output, scale1 and Metal, converted coordinates
matched those raw values. Keyboard/window accessibility controls worked. This
establishes unreliable automated delivery before game conversion, not a proved
application DPI bug or a verified human mouse flow. No input offset/workaround
was added. Scripted SDL verifies both real matching coordinates and these
cancellation boundaries.

The native arm64 Metal app loaded the same earned789 save through the regular
L/Return menu and advanced the real loaded Hunter to792, cargo1 and edge4/5.
A final native continuation after the strict birth-floor change reached4266:
seven actual kills/unloads, five Meat and41 Millet consumed. After two further
paused ticks, native F9/F5 restored the complete4266 World exactly; all three
animal/cargo/Food conservation equations also held in that native save.
The preceding same-UI session observed actual Hunter and wildlife movement,
1x/2x/4x rendering and exact loaded-Hunter F5/F9 at792; the final birth-only
change was followed by a further supplied-data and native runtime check.
The app and its dependencies are native arm64 Mach-O/SDL3/system libraries;
no Windows binary, VM, debugger or Wine is used. Owned test windows were closed.
Private input and current native reports remain under
`.local/agri-mac03/native-ui-01/`, `native-city-01/` and `native-strict-01/`.

Final `tools/alpha_check.py` acceptance is **PASS**: **371/371 Debug**
(142.562s), **371/371 Release** (139.791s) and **371/371 ASan/UBSan** (718.239s),
with no failures or skips. The same unchanged runner also passed general-profile
100,000-tick endurance and12 real JSON roundtrips in each configuration,
3,000-frame Debug/sanitizer render stress,100 menu lifecycles and the actual
Original-data checks. These complement the dedicated Hunting acceptance;
they do not establish Original hunting parity or unassisted human acceptance.
Independent fresh-library Debug/Release comparisons passed74/74 each, with
literal historical cases, classifications and observations unchanged. Eleven
explicit Original-file guards retained SHA-256, size, mode and mtime.

All builds target native arm64. Local Debug/sanitizer use assertion-enabled
`-g1 -O1`; Release retains normal flags. The initial complete builds took
567.8/617.969/1063.598s. The strict empty-grass birth admission and new negative
control were compiled into all three isolated builds before their checks.
The first full Debug suite then found only two stale synthetic assumptions:
known-rule range ended at28, and a compact-menu click used an obsolete literal
position. Tests now retain every historical expectation, explicitly add29 and
unknown30, and click the actual enabled Data Folder control. No gameplay code
changed after that first369/371 run.

The initial failed report, complete Debug JUnit/inventory/log and original
visual bytes are preserved in `.local/agri-mac03/alpha-check.json` and
`alpha-initial-debug/`. The final run uses unchanged public alpha checks, with
a private guard allowing only those exact existing isolated build directories
and a fresh report; every target is reconfigured/rebuilt and every registered
case rerun. Initial visual roots were archived before fresh captures. No test,
assertion or individual deadline was skipped or relaxed. Final results and the
runner/source audit are `alpha-verified-check.json`, `alpha-final-audit.json`
and the49-entry `validation-sources-03.json` under `.local/agri-mac03/`. A final
terminal-blank-line cleanup affects only the optional native-tool support
header; both tools were rebuilt and supplied-data Hunting rerun. Its matching
commit fingerprints are retained in `validation-sources-final.json`.

## Playable Fishing (AGRI-MAC02)

Select **F Playable Fishing (rule28)** in the regular menu, or launch:

```sh
build/openemperor --data "$PWD/.local/gog-extracted/app" \
  --sandbox Cities/Chengdu.map --sandbox-rules sandbox-city-v16 \
  --playable-fishing
```

Use the user's actual supplied installation and map path. This explicit
AUTHORED Rule28/schema44 successor retains all five Playable Agriculture crops
and adds Fish2 through one six-column Food authority. Rule27/schema43 and all
older generations keep their own exact contracts. No Original executable or
Windows runtime is used. The [fishing contract](original-economy/agriculture.md#playable-fishing-agri-mac02)
documents finite ecology, portion units, timing, water admission and equations.

Shift-F selects the paid Fishing Quay; R cycles its four orientations. The
complete outline includes the exterior dock and required eight-water/two-land
context. Build road-connected Houses, Water, Ancestor, a Market and an inherited
Farm/field to earn residents and workers. Full Quay staffing, operation, no fire,
a real road entrance and a reachable safe-water ground are required. Select the
Quay or its actual boat to inspect stock, reservations, work, route and cargo.
Pause/resume it; no Fish may enter its inventory before physical return and
unloading. Inspect Market arrivals and the House Goods section for actual Fish
receipts/consumption. Save with F5 during boat movement and delivery, reload with
F9, then continue. Z cycles three zoom levels. The boat is an explicitly labelled
authored visual fallback; source-qualified static Quay art has authored poses.

Run the complete native arm64 pipeline with fresh paths:

```sh
python3 tools/alpha_check.py --system-sdl --jobs 2 \
  --build-dir .local/agri-mac02/alpha-debug \
  --release-build-dir .local/agri-mac02/alpha-release \
  --sanitize-build-dir .local/agri-mac02/alpha-sanitize \
  --report .local/agri-mac02/alpha-check.json \
  --data "$PWD/.local/gog-extracted/app"
```

`playable-fishing-world` earns paid population/staff, actual outward boat
movement, target work, finite catches, return, unloading, both physical delivery
legs and actual consumption of all six Foods. It covers all four orientations,
atomic refusals, late Quay construction after five Farms, staffing competition,
pause/fire, full storage, rejected/blocked land deliveries, blocked water routes,
begun-edge safety, two-boat competition, depletion/regeneration and deterministic
12,000-tick continuation. No positive setup injects Fish or Food.
`playable-fishing-save` checks schema44 boat/work/cargo and delivery continuations,
full five-cell dock entrances and real Inspector/food returns, Recovery, hostile
and duplicate-key input, source binding, atomic writes and historical isolation.
`playable-fishing-presentation` drives the regular menu, paid Quay construction,
actual boat picking, ten pure frames, mid-edge F5/F9 and later consumption under
scripted SDL. `playable-fishing-cli` checks explicit selection and conflicting
arguments. The existing synthetic/real building-profile tests exercise all four
Quay rasters, shared deduplication, SHA/path/budget refusal and old selectors.

For additional supplied-data evidence, build the isolated technical launcher:

```sh
cmake --build build --parallel 2 --target openemperor-fishing-native-playtest
build/openemperor-fishing-native-playtest "$PWD/.local/gog-extracted/app" \
  "$PWD/build/OpenEmperor.app/Contents/Resources" Cities/Chengdu.map \
  "$PWD/.local/agri-mac02/actual-data-fresh"
```

This requires an app build with its prepared Compatibility metadata. Its fresh
private output contains paid-only saves, actual event witnesses, exact F5/F9
checkpoints and three zoom captures. Planning uses normal World admission and
the existing navigator. It may legitimately refuse a map/layout without suitable
water, complete shoreline geometry or legal roads. It never changes source
models or invents stocks to make a test pass. This is **scripted SDL software**,
separate from running the actual native application and from a human playtest.
Open the captures and verify the earned save in the native app; report each tier
separately. Do not call automation an unassisted human acceptance.

Supplied-data testing on `Cities/Chengdu.map` earned the complete Fish and Millet
chain without model edits or stock/population injection: by tick2040, six boat
allocations had caught18 portions,15 had unloaded/reached the Market,11 had
reached Houses, one Fish and17 Millet portions had been consumed. Five exact
schema44 F5/F9 checkpoints cover paid-empty setup, a moving loaded boat, a moving
Fish courier, first consumption and later movement. All three zoom captures
were opened. The bounded layout planner found no layout on Baoji or connected
layout on Anyi; those are planner limits, not proof those maps cannot host a
city. Xia/Banpo supplied no ground under this conservative water policy.

The actual native arm64 SDL3/Metal app passed regular F selection, empty Baoji
scene startup, earned Chengdu loading, visible boat motion and1x/2x/4x rendering.
Native F5/F9/F5 retained the exact World at tick2043 with cargo3 and edge4/5.
Native continuation to2811 increased dock receipts15→24, Fish consumption1→2
and Millet consumption17→22; the saved state loaded paused again. The native
mouse tier remains **NOT_VERIFIED**: automated coordinate clicks reached SDL
as raw `(0,0)` before application conversion, while keyboard and accessibility
window controls worked. No speculative DPI/offset workaround was added.
Quay placement, boat picking and inventory inspection passed scripted SDL;
this does not claim native mouse or unassisted human acceptance. The private
native report/diagnostics remain under `.local/agri-mac02/native-city-01/`.

The complete registered suite passed **367/367 in each of Debug, Release and
ASan/UBSan**, with zero failures or skips. Independent Debug/Release core parity
passed74/74 with literal-equal case results/classifications and the maintained
public report. Eleven explicit Original-file guards retained SHA-256, size,
permissions and mtime. Debug/sanitizer used assertion-enabled `-g1 -O1`; Release
used normal flags. The native binaries are arm64, with SDL3 and native system/
Homebrew dependencies; no Windows runtime is involved.

The first full Debug run passed364/367. Its three failures were stale test
expectations: the next Object value is now Quay, and regular F now explicitly
selects28 while Advanced F retains11. Tests retain all historical rule/profile/
policy assertions and add the explicit new boundary. No gameplay code changed
after that run. The initial report and complete Debug evidence are preserved
under `.local/agri-mac02/alpha-check.json` and `alpha-initial-debug/`. The same
isolated builds were reconfigured/rebuilt, then all three complete suites rerun
through unchanged alpha runner checks, with a private guard permitting only
those exact existing build paths and a fresh report. Visual diagnostics use
fresh output directories. No individual test deadline or assertion was relaxed.
The compiler-only budget is3600s; the native instrumented build took1924.509s.
The final pipeline report/audit use `alpha-verified-check.json` and
`alpha-resumption-audit.json` under `.local/agri-mac02/`.
All remaining alpha components passed: general-profile100,000-tick endurance
with12 real JSON roundtrips per build,3,000 render frames in Debug and ASan/UBSan,
100 menu lifecycles and unchanged checksums for the nine Original files used by
the runner. These general-profile checks complement the dedicated six-Food
paid-world tests; they do not prove Original fishing parity or human acceptance.

## Playable Agriculture (AGRI-MAC01)

The explicit Rule27/schema43 mode is AUTHORED macOS gameplay. The
Original executable and all Windows runtime analysis remain unexecuted and
are not dependencies of this mode. Historical tests below keep their own
Original evidence boundaries.

Use new isolated arm64 paths and native parallel2 builds:

```sh
cmake -S . -B .local/agri-mac01/build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build .local/agri-mac01/build-release --parallel 2
ctest --test-dir .local/agri-mac01/build-release --output-on-failure
python3 tools/alpha_check.py --system-sdl --jobs 2 \
  --build-dir .local/agri-mac01/alpha-final-debug \
  --release-build-dir .local/agri-mac01/alpha-final-release \
  --sanitize-build-dir .local/agri-mac01/alpha-final-sanitize \
  --report .local/agri-mac01/alpha-final-check.json \
  --data "$PWD/.local/gog-extracted/app"
```

The data argument names the user's own exact supplied installation; change it
explicitly if needed. Never overwrite an existing evidence path. The alpha
runner configures arm64 Debug/Release/ASan-UBSan builds and records actual
registered test results, endurance/JSON roundtrips and rendering/session checks.

`playable-agriculture-world` earns actual residents/staff and all five typed
harvests, Farm/Market/House movement, quality witnesses and consumption in paid
Worlds. It checks crop-specific conservation, finite/full stocks, pause, routes,
staff loss, fire, multiple producers, long continuation and inherited Tea/Silk.
`playable-agriculture-save` checks schema43 moving cargo/progress, deterministic
continuation, Recovery, source/hostile input refusal, atomic writes and frozen
schema40/41/42 separation. `playable-agriculture-presentation` drives regular P
menu/map admission, paid tools, real World ticks, inspectors and F5/F9 under
isolated scripted SDL; it does not itself prove native/human acceptance.
`playable-agriculture-cli` checks explicit selection and invalid/conflicting
arguments without launching gameplay or touching source/settings files.

Native application/Original-asset checks and actually opened screenshots are
reported separately from these authored-data tests. On the local arm64 macOS
host, the native application rendered its regular menu, accepted P and opened
Playable Agriculture setup. The supplied Original directory and
`Cities/ASSR-Baoji.map` passed preflight. Desktop automation stopped when the
computer-use tool reported a user change; native city-scene/human gameplay
acceptance is **NOT_RUN**, not inferred from scripted SDL. The native binary
uses SDL3, system zlib, libcrypto, libc++ and libSystem; no Windows runtime or
external debugger is required. Rice uses the verified static paddy art; no
unqualified growth overlay is enabled. Exact Original harvest, hunting/fishing
and native raw-to-Food processing remain outside this PR.

Local macOS arm64 validation completed **363/363 registered tests in each of
Debug, Release and ASan/UBSan**, with zero failures/skips. The Agriculture
tests include all five crops saved during actual cargo movement on both
delivery legs and a 12,000-tick deterministic paid-city continuation with
Tea/Silk. The additional general-profile alpha checks passed 100,000 ticks
and 12 real JSON roundtrips per build, 3,000 render frames in Debug and
ASan/UBSan, and 100 menu lifecycles. Independent Debug/Release core parity
remains 74/74 with unchanged case results and classifications.
The alpha Original-data check verified nine used files unchanged; the five
explicit source guards also preserved SHA-256, size, mode and mtime.

The private final report is `.local/agri-mac01/alpha-verified-check.json`,
with actual inventories/JUnit under the three `alpha-final-*` builds.
Initial reports are preserved: the sanitizer compiler exceeded the 1800s
build-command limit, and the first Debug suite exposed an incorrectly
configured private visual output root. The same isolated builds were
continued with unchanged alpha runner components, a 3600s compiler allowance
and fresh visual subdirectories under `.local/oe61/agri-mac01-alpha-*`.
The earlier Debug results were archived before rerunning all three suites.
No test deadline or assertion was relaxed. Debug and sanitizer builds used
`-g1 -O1` with assertions enabled; Release used its normal flags. Package
publication/notarization was not requested or validated.

<a id="agriculture-foundations-agri-01"></a>

## Agriculture foundations and material plantations (AGRI-01–03)

Read the [Agriculture gate](original-economy/agriculture.md) and
[source contract](reverse/original-agriculture-source-contract.md). Rule24 has
paid verified construction and five-kind Food/save foundations, with production
explicitly locked until Original tending/harvest timing is fully proved. Tests
must establish that no calendar/staffing/UI/restore path bypasses the lock;
positive growth/harvest/House-quality claims are not supported.

```sh
cmake -S . -B .local/agri-02/build-release -DCMAKE_BUILD_TYPE=Release \
  -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT="$PWD/.local/gog-extracted/app"
cmake --build .local/agri-02/build-release --parallel 4
ctest --test-dir .local/agri-02/build-release --output-on-failure
```

`original-agriculture-save` checks exact schema40/catalog/source identity,
canonical five-kind widths, hostile JSON/duplicate/member refusal, no migration,
Recovery and continuation. Its orchard cases use independently authored raw29
metadata to prove that inspection does not grant a named Production/Agriculture
capability, change26–28 or append Fruit to the five-kind catalog. Hostile sixth
stock columns, crop/catalog relabels and Fruit keys must leave World, funds, IDs,
source bytes and existing save bytes unchanged. These are negative authority
checks, not a fruit growth/harvest implementation.
`original-agriculture-housing` checks paid complete
Farm/Field footprints, range/parent/cost and Rice fertility100, refused demolition,
staff/pause/fire/calendar non-production and hostile production/quality authority.
`original-agriculture-presentation` drives explicit SDL menu/tools/F5/F9 and
verifies the visible production lock and pure rendering. These are automated
checks, not native human acceptance or complete agriculture gameplay.
Its Rice cases exercise prepared eight-neighbor connectivity, source sprites,
placement/cancel, alpha picking, F4 comparison and F5/F9 without production.
The building-profile tests qualify the separate schema6 inactive Rice atlas,
all256 mask selections, native RGBA/anchors, atomic malformed-input refusal and
the unchanged historical schemas1–5 and combined64 MiB budget.
The building-profile suite also explicitly refuses model29 as a World building
body: its menu identity cannot qualify a generic orchard sprite. Existing
`original-industry-world`, `original-industry-world-real` and
`original-industry-save` remain the paid Tea/Lacquer/RawSilk regression controls;
their authored timing is not Original orchard lifecycle proof.

AGRI-03 extends the explicitly selected Agriculture lineage as Rule25/schema41.
The following tests exercise the current contract:

- `original-plantations-world`: paid costs/complete geometry, matching ranged
  multi-plant ownership and32-plant bounds; no-worker/pause/road/fire gates;
  finite readiness, actual land movement, pickup, source return and regrowth;
  full storage, loaded output road cuts and actual Tea/Lacquerware/Silk House
  arrivals plus consumption. It observes completed delivery events before the
  existing bounded latest-trip rows are compacted. Foreign-source planting on
  a grower's actual cell or begun next edge must be refused atomically.
- `original-plantations-save`: strict schema41 markers/catalog, exact saved
  work/readiness/worker cargo/receipts, growth/outward/picked/returned phases,
  deterministic continuation and Recovery, malformed authority refusal,
  historical-target byte preservation and cross-generation rejection.
- `original-plantations-presentation`: scripted actual paid tools, selected
  source and range, inspectors, real worker visibility, saved-growth sprites,
  F4/F5/F9 and pure frame work. `plantation-visual-profile-synthetic` and
  `plantation-visual-profile-real` cover the16-image plantation supplement, native
  source geometry, malformed-input atomicity and unchanged historical budgets.
- `original-plantations-food-adapter`: expressly retained Rule25 authored
  Wheat/Millet80-tick production, one productive field per Farm, paid crop
  identity, actual FoodQuality20/80 arrivals and consumption, pause/full-store/
  natural-fire gates, strict schema41 replay/Recovery and hostile crop relabels.
  Independent controls keep all Rule24 Food and Rule25 Rice/Cabbage/Soy closed.
  A Food-positive authored House model requires actual Food/Water/Ancestor
  input before the three plantation luxury chains reach consumption.

AGRI-02B remains PARTIAL. `original-crop-rules` exercises326 bounded source-rule
checks for the five model/resource/slot identities, the distinct growing-period
query and end-slot growth veto, work-byte boundaries, tending flags, decay's
0xc000 mask, quantity cap, raw base-yield division, runtime-fertility byte
conversion and signed16-bit work waits. It links only the pure
crop-rule library and grants no World production or saved state.
`original-plantations-food-adapter` additionally builds all five field types
within the unchanged three-Farm limit. Both Wheat and Millet reach actual
House consumption while Tea/Silk/Lacquerware remain consumed. The paid,
staffed Rice/Cabbage/Soy Farm retains the published no-origin contract. Its
schema41 write/read and103-tick continuation preserve the complete snapshot.
This is an AUTHORED-model compatibility control. Positive Rice/Cabbage/Soy
Food/Grower and unchanged-native-model progression acceptance remain unavailable.
`original-agriculture-presentation` checks the selected field's parent workers,
actual crop stock/departures, explicit Grower/harvest lock and initial detail
visibility without World mutation. Its private `rice-inspector.png` capture is
available alongside the existing rice topology captures.

```sh
cmake --build .local/agri-01/build-release --parallel 4
ctest --test-dir .local/agri-01/build-release --output-on-failure
ctest --test-dir .local/agri-01/build-debug --output-on-failure \
  -R '^(original-crop-rules|original-agriculture-(save|housing|presentation)|original-plantations-(world|save|food-adapter))$'
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
ctest --test-dir .local/agri-01/build-sanitize --output-on-failure \
  -R '^(original-crop-rules|original-agriculture-(save|housing|presentation)|original-plantations-(world|save|food-adapter))$'
```

AGRI-02B validation passed the337-case Release suite after regenerating the
public parity report from a fresh74-case comparison and rechecking its contract.
The report adds only the two new crop-rule source fingerprints. Its existing
case observations and classifications remain literal. Debug and ASan/UBSan
each passed the seven selected regressions, followed by a rebuild and successful
run of the final326-check pure target. The isolated real-Rice SDL test and both
synthetic/native-asset inspector captures were also checked. These results
cover the implemented arithmetic, preserved contracts and read-only inspection.
Positive new-crop production and native human acceptance remain open.

`PlantationsFixture.h` builds its full228×228 map and model independently.
Every road, source, plant, processor, warehouse, Market and House is paid through
World commands. The earlier authored lower-House Food0/Water0 positive controls
remain separately identified. `PlantationFoodAdapterTests.cpp` requires positive
Food1 plus Water/Ancestor service and earns real Wheat/Millet deliveries before
luxury consumption. No stocks, harvests, residents or successful
arrivals are injected. This is separate from a native-model paid-city result.
Growth80, finite unit yield and five-tick land movement are authored; tests must
not label them Original time/harvest parity. Grower graphics retain their named
fallback until their production visual contract is implemented.

In an existing configured build tree:

```sh
cmake --build build --parallel 2 --target \
  openemperor-plantations-world-tests openemperor-plantations-save-tests \
  openemperor-plantation-presentation-tests openemperor-original-building-visual-profile-tests \
  openemperor-plantation-food-adapter-tests openemperor-plantation-visual-tests
ctest --test-dir build --output-on-failure \
  -R '^(original-(plantations-(world|save|presentation|food-adapter)|building-visual-profile(-real)?)|plantation-visual-profile-(synthetic|real))$'
```

After the corresponding Original test root is configured, the presentation
executable also accepts `--real "$PWD/.local/gog-extracted/app"`. Its captures
stay under ignored `.local/agri-03/plantation-presentation/`; open and inspect
them. Synthetic/direct-render results, scripted SDL, native delivery and human
acceptance must be reported separately. Repeat focused World/save/visual tests
in Debug and ASan/UBSan, then run the appropriate historical regression suite
and literal schema1–40 controls. Current-header/current-library comparisons
must use fresh small private outputs. Do not overwrite protected fixtures or
recreate multi-gigabyte traces. The new source proofs stay under ignored
`.local/agri-03/`; Original files retain hash/size/mode/mtime guards.

The AGRI-03 Release suite passes all336 cases, including targeted reruns of the
updated Rule25 admission matrix and freshly measured parity-report contracts.
The seven focused plantation/visual/legacy-Agriculture cases also pass in Debug
and ASan/UBSan (macOS LeakSanitizer disabled). Fresh current-header/current-library
collectors preserve123 complete historical SaveDocuments,25 DTO controls and
four indexes for schemas1–39:3,184,025 literal bytes against both protected
reference sets. Rule24/schema40 remains separately covered by the unchanged
Agriculture save tests. The refreshed74-case parity report keeps all earlier
classifications and observations; it does not establish plantation clock parity.
The explicit Original-asset SDL presentation run passes and its six captures
were opened and inspected. All1,558 protected Original/earned inputs retain
bytes, size, mode and mtime. Native-model city and human acceptance are NOT_RUN.

After building the corresponding targets in a configured tree, the focused
identity, World, persistence and visual-profile checks are:

```sh
ctest --test-dir .local/agri-02/build-release --output-on-failure \
  -R '^original-(agriculture-(save|housing)|industry-(world(-real)?|save)|building-visual-profile(-real)?)$'
```

`food-batch-arithmetic` covers independently authored1/3/5/16-kind arithmetic,
canonical physical portions, weighted scores and checked overflow. Historical
Food World/save, deadline Food, market, goods, housing, movement, Recovery and
all-generation checks must still pass. Repeat focused checks in Debug and
ASan/UBSan (disable unsupported macOS LeakSanitizer explicitly).

The AGRI-02 foundation baseline passed 330/330 Release tests and eight
focused unique cases in both Debug and ASan/UBSan, including targeted reruns
after correcting a test iterator and adding historical-save overwrite refusal.
LeakSanitizer is disabled on macOS. The unchanged core comparison passes 74/74
classified cases; this is not Agriculture timing parity. Fresh current-header/
current-library collectors match 123 complete SaveDocuments, 25 DTO controls and
four indexes across schemas1–39 (3,184,025 literal bytes) against both protected
reference sets. All 1,558 protected Original/earned inputs retain bytes, size,
mode and mtime. These results establish the closed production boundary and
historical controls; actual new crop production and human acceptance remain open.
The Rice presentation refinement passes ten related Release graphics cases,
the explicit Original-asset SDL scene run and two focused ASan/UBSan cases
(LeakSanitizer disabled). Its five native 2× scene captures were opened and
inspected. This uses authored map/model inputs and fingerprinted Original pixels;
it is separate from a native human playtest. Simulation and persistence code,
the schema5 resource and historical visual selections remain unchanged.

Full CTest is separate from literal historical schema1–39 document comparisons
and paid creator/restore continuations. Use small fresh ignored outputs and
preserve protected originals/earned inputs; do not regenerate multi-gigabyte
traces. Original research uses read-only `.local/gog-extracted/app`; raw windows,
private checkers and diagnostic reports stay ignored under `.local/agri-02/`.
Existing optional OE52/OE61/OE62 visual checks retain their feature-owned output
roots and explicit earned-save inputs below.

## Original walker families and full cycles (OE62)

The [OE62 contract](rendering/oe62-original-walker-animations.md) inventories
every actual CourierRole, source-bound and curated associations, frame/foot
semantics, retained markers and Original timing limits. Build the current app
so its metadata-only `walker-animations.json` is copied beside the executable.
The complete optional profile requires both exact SprMain and SprMain2 pairs;
custom profiles and historical schema1–6 keep their separate behavior.

```sh
ctest --test-dir build --output-on-failure -R 'walker|resource-group|original-(culture|music-venue|venue-house-service)|bridge|ramp|movement|begun|road|save|recovery'
```

`walker-animation-profile` checks compact clips, composed reflection and idle,
complete cycles, direction changes, strict schema7 fields, historical schemas
and unchanged320-alias/256-image/64-MiB bounds using original-free fixtures.
`walker-animation-compatibility-fingerprints` checks complete twelve-role
selection, atomic four-file dependencies, missing/tampered/unsafe resources,
symlinks and custom/historical fallback. Existing walker profile, pose,
software/Metal flip, Inspector, Market, Service and Health tests remain required.

For productive source integration, supply explicit normally paid Rule18 and
Rule23 OpenEmperor saves. Never point F5 at protected evidence or personal saves.
Use a fresh ignored output parent:

```sh
cmake -S . -B .local/oe62/build-release -DCMAKE_BUILD_TYPE=Release \
  -DOPENEMPEROR_USE_SYSTEM_SDL3=ON \
  -DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT=/path/to/emperor \
  -DOPENEMPEROR_OE62_RULE18_TEST_SAVE=/explicit/earned-rule18.save.json \
  -DOPENEMPEROR_OE62_RULE23_TEST_SAVE=/explicit/earned-rule23.save.json \
  -DOPENEMPEROR_OE62_VISUAL_OUTPUT_ROOT="$PWD/.local/oe62/visuals"
cmake --build .local/oe62/build-release --parallel 2
ctest --test-dir .local/oe62/build-release --output-on-failure
```

Compare complete World and canonical SaveDocument bytes around actual renders,
pointer probes, pause/resume and F5/F9. Run separate creator/restore processes
and compare full per-tick documents/digests, literal checkpoints and real cargo,
arrival, House Music96 and retirement evidence against the OE61 baseline.
One PNG is insufficient: inspect consecutive frame sequences across complete
cycles and last-to-first transitions at1280×800/1600×900/1920×1080 and1×/2×/4×.
Verify opaque hits, transparent misses, common feet, real current edges, road
and building composition, borders and existing fire/smoke overlays. Keep
source contact sheets, synthetic direct renderer checks and actual productive
software-SDL frames separate. Open every generated image; measure memory and
render time using the same scene/camera/backend rather than treating test
duration as FPS. Recheck all twelve prohibited frame-work counters and the
protected input bytes. Repeat focused Debug and ASan/UBSan checks, historical
schemas and Rule18 Golden City. Native human acceptance remains separate.

## House graphics and paid-starter presentation (OE58/OE59)

Keep the [human report](qa/oe58-human-playtest.md) separate from software-SDL
results. The [OE59 contract](rendering/oe59-original-vacant-houses.md) binds the
pinned fresh Common purchase to group `0x47a`, variant0, physical1508. Its native
158×88 image uses the existing Type30 base12800 and front-cell anchor79,68.
Selection requires the actual2×2 Common body, exact empty Vacant2 state and a
matching Housing row with no first admission; the renderer adds no saved
authority. The
[OE58 authored foundation](rendering/oe58-vacant-house-visual.md) remains the
fallback for unavailable artwork, unsupported lifecycle states and F4.
Ordinary setter group `0x471` and Shelter3's1509 image are not Type2 substitutes.
Use the actual production View, lifecycle and menu tests:

```sh
ctest --test-dir build --output-on-failure -R 'original-(house-visual|house-inspector|starter-availability-menu|player-mode|menu)|native-input|map-rules|map-permissions|save|recovery'
ctest --test-dir build --output-on-failure -R '^original-(house-evolution-(synthetic|real)|housing(-stages)?-(world|world-real|save)|house-inspection(-real)?|building-visual-profile(-real)?|building-paid-production-view)$'
OPENEMPEROR_UI_CAPTURE_DIR="$PWD/.local/oe59/house-captures-01" ctest --test-dir build --output-on-failure -R '^original-house-visual-production-view$'
./build/openemperor-original-menu-session-tests --starter-availability-capture .local/oe58/menu-captures-01
./build/openemperor-original-menu-session-tests --starter-availability-real /path/to/emperor .local/oe58/menu-real-01
```

Configure the real-data tests with
`-DOPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT=/path/to/emperor` and the normal copied
application resources. Choose fresh output roots and preserve the original
inputs. The House profile checks all16 native House entries, strict Type2/Shelter
registration separation, exact RGBA/alpha, eager deduplication, named fallbacks
and unchanged budgets. The complete core/House/Original-building profile now has
56 physical textures and4,770,512 RGBA bytes, including the two OE60 farm bodies
and the OE60.5 field stages; the shared Well and Millet-stage5 image still avoid
duplicate uploads. Historical schema1/2 supplements retain their original
ten-/twelve-body selection and field fallbacks.
The paid View checks the four-house Xia/Normal starter, the actual fifth-House
purchase and preview, real Space-driven admission to Shelter3, complete F5/F9
state/byte equality, rejection of a forged formerly occupied Vacant state,
native alpha picking, foreground/camera clipping and pure render/hover queries.
Record their actual results for the tested source before claiming acceptance.

The authored menu case separates map admission from failed layout placement, retains complete
previous World/files, cancels focus/layout-boundary presses, and verifies that
Empty cannot bypass failed map rules. Its real-data counterpart checks actual
Loulan refusal and explicit Empty startup at1280×800/1600×900/1920×1080, full
F5/F9 equality and the unchanged Xia paid starter. Open every new capture;
PNG creation alone is not visual acceptance. Native human, external-display,
clean-Mac and distribution checks retain separate results. Run the full Release
suite, focused Debug/sanitizers and complete historical save comparisons before
accepting a presentation change.
Original binary-save graphics, original runtime variation and whole-scene
parity remain separate from this fresh-purchase binding; no original EXE
execution or native human acceptance follows from the scripted tests.

## Crop dispatch, yield inputs and raw transport (AGRI-02C)

```sh
cmake --build build --parallel 4 --target openemperor-original-crop-dispatch-tests \
  openemperor-original-crop-yield-tests openemperor-original-crop-transport-tests
ctest --test-dir build --output-on-failure \
  -R '^original-crop-(rules|dispatch|yield|transport)$'
```

The additive dispatch tests check independent staffing-tier expectations,
all256 old counter bytes, exact invocation boundaries, caller-supplied quotas
and rejected signed-multiplication overflow. Yield-input tests enumerate the
five typed fields, raw event bytes/states/selectors and every physical
quantity0–10000 through shared integer-base arithmetic. Raw transport tests
check all256 resource bytes, five-bin matching/empty order, explicit capacity,
credit overflow, debit, retained/cleared identities and actual Cart accepted/
residual quantities. The supported nonnegative word-safe API domain is explicit.
Native Farm bin fields are DWORDs and their constructor starts with stock0.

Run complete Release, Debug and ASan/UBSan suites, including persistence,
historical profiles and the existing19,584-tick paid mixed Agriculture city.
That city is a positive control for approved Wheat/Millet/material production
and a zero-origin control for Rice/Cabbage/BeanCurd. Actual new-crop field work,
harvest, FoodQuality, House progression and native Food Grower animations still
depend on the [activation contract](original-economy/agriculture.md#crop-completion-and-decision-boundary-agri-02c).
Keep AUTHORED World fixtures, Original-model/source assertions, scripted SDL
and human acceptance explicit in the result.

AGRI-02C validation on2026-11-15 passed351/351 Release tests,351/351 Debug
tests and351/351 final ASan/UBSan tests, with zero skips. Debug coverage comprises
the complete348-test initial configuration plus the three explicitly enabled
earned-city visual cases. All three final configurations register the same351
test names. ASan/UBSan used Debug assertions, `-g -O1`, leak detection disabled
on macOS and immediate UBSan failure. The initial sanitizer suite passed350/351
with a missing temporary data directory in `original-road-ground-pixels`.
That case then passed20 isolated repetitions and the complete351-test rerun.
Its transient filesystem cause remains unproven. All attempts used the same
gameplay and fixture source.

The new pure checks passed2,790 dispatch,282,074 yield-input and242,123 transport
assertions. Three fresh private receipts passed281 source assertions over57
byte-checked windows. Independent core parity passed74/74 with identical
non-fingerprint public results. Of149 existing simulation/persistence/app paths,
147 remain literal-equal to merged AGRI-06 and only additive `CropRules.h/.cpp`
operations change the other two. Existing World, app and save paths remain exact.
The paid two-cycle city, historical profiles, save/Recovery, Original-model and
earned-city building/walker checks all ran. Meaningful Debug and sanitizer
captures were opened. Scripted SDL inspection establishes its stated rendering
scope. Native human acceptance remains pending. The six guarded Original/earned
inputs retain their hashes, sizes, modes and modification times.

## Further Original Agriculture reconstruction

```sh
cmake --build build --parallel 4 --target openemperor-original-crop-lifecycle-tests \
  openemperor-original-food-rules-tests openemperor-map-tests
ctest --test-dir build --output-on-failure \
  -R '^(original-crop-(rules|lifecycle|dispatch|yield|transport)|original-food-rules|original-goods-rules-(synthetic|real)|emperor-map-reader)$'
```

The lifecycle test checks all65,536 work words for each Food field, literal
end slots/subslots, inactive fields, zero and boundary quantities, retained
assignment/wait intent and completed-old-slot ordering. These are explicit
events, not an independently advancing clock or successful actor/harvest.
The map test reuses synthetic container fixtures to exercise the bounded
header query, signed low-word selectors, unknown values, multipart/profile
refusal, compressed-block boundaries and input immutability. It grants no
complete-map loadability, textual climate identity or World terrain authority.

The Food test covers exact normal House event gates and finite consumption,
all nonnegative signed-WORD populations, raw score boundaries, recipe grade
selection and nine-category Mill arithmetic. Literal ingredient/availability
vectors cover resource order, separate vetoes, Salt-before-Spices clipping,
grade5's actual alternatives,100-unit rounding, partial/zero outputs and
positive opaque native returns. All128 base-veto combinations, supplement
overflow boundaries and a composed positive-availability/empty-request case
exercise the source boundaries without claiming produced Food.

Run the complete Release suite and the affected Debug/ASan/UBSan crop, Food,
goods and map cases. Refresh the independent core-parity report against fresh
matching archives; compare its non-fingerprint results to the protected
baseline. Keep every pre-existing simulation/app/persistence file literal and
retain original source hashes, lengths, modes and modification times. These
pure/read-only changes require no new visual or human acceptance claim.

Validation on2026-11-15 passed353/353 Release CTests with zero skips, plus
9/9 affected cases in each of Debug and ASan/UBSan. The sanitizer configuration
retains Debug assertions with `-g -O1`, disables leak detection on macOS and
halts on UBSan failure. The new lifecycle and Food executables respectively
pass12,791,315 and1,746,768 independent assertions. The independent core
comparison passes74/74; all public results except the four new source-file
fingerprints remain identical to merged AGRI-02C.

Eight fresh private receipts pass590 assertions across154 overlapping
byte-checked windows. All152 pre-existing simulation/app/persistence files
remain literal-equal to baseline `0a3901d`; the separate map query is additive
and leaves the historical parsed-map DTO untouched. The six guarded Original/
earned inputs retain SHA-256, size, mode and modification time. The complete
Release suite includes historical save/Recovery, paid mixed-city and existing
scripted SDL checks. Fresh industry overview and consecutive walker-frame
captures were opened. This validates their stated automated scope, not native
human acceptance or positive production from the three locked crops.

## Original Food Grower source events (AGRI-02D)

```sh
cmake -S . -B build
cmake --build build --parallel 4 --target openemperor-original-crop-selection-tests \
  openemperor-original-crop-grower-tests openemperor-original-crop-harvest-tests \
  openemperor-original-crop-events-tests openemperor-original-crop-lifecycle-tests
ctest --test-dir build --output-on-failure -R '^original-crop-'
```

The selection test checks exact independent gate tables, all physical quantities
and Food work words, zero-quantity mark-clearing order, native cached-queue ties,
the2000-node bound and only post-actual-success initialization/counter effects.
The worker test checks all signed-WORD waits and yield words, movement/source
status bytes, early status mutation, state4, ordinary6–13 callback slices,
counter double-debits, active assignment cleanup and represented reset.
Neither actual entity allocation nor physical movement is fabricated by these
tests; those observations remain explicit API inputs.

The harvest test covers32 literal rounding vectors, an independent8,192-case
exact-rational differential, all PC/RC combinations, physical quantities,
every work word for all five Food models, history-slot effects, one actor WORD,
numeric-to-WORD narrowing, separate carry, repeated callback, expiration and
host-FPU independence. Tending reuses the existing work operation and verifies
complete assignment/counter clearing with quantity/history retained.

The event test composes two distinct targets of the same crop,51/25 work waits,
field growth/decay, actual marked callback effects, supplied route retry/return
results, typed bin credit, full-bin overflow, failed return, cleanup and complete
value replay. Each supplied movement event has its own begin/body/epilogue.
It also exercises late callbacks after expiration and source-inactive body
continuation. Its explicit fertility100/unit-region/PC53 operands and movement
results are synthetic resolved controls, not admitted live city facts. The
source Word retained after receipt is historical memory awaiting reset, not a
second active cargo credit. Source bin/cart bookkeeping is not an accepted-stock
authority.

Run full Release, Debug and ASan/UBSan regression suites against the exact
source tree and fresh matching archives; refresh independent core parity before
its contract check. Preserve the Original/earned input hashes, sizes, modes and
modification times. Existing World tests cover historical paid production,
pause/fire/path behavior, canonical saves and Recovery. No new active Original
Food Grower World mode/save is present: positive physical Farm work/return,
new-worker pause/fire/path admission, active-work or loaded-worker save/load,
hostile new-schema refusal and native human acceptance remain unperformed.
They are listed as activation requirements in the
[AGRI-02D/02E matrix](original-economy/agriculture.md#original-food-grower-reconstruction-agri-02d).

Validation completed on2026-11-16:357/357 Release,357/357 Debug and357/357
ASan/UBSan CTests, with zero skips. All configurations register the same357
names. ASan/UBSan retains Debug assertions with `-g -O1`, macOS leak detection
disabled and immediate UBSan failure. The final supported-domain header-comment
clarification changed no executable behavior; the two affected selection/event
cases and the refreshed parity-contract case then passed in each configuration.
Fresh matching archives pass the independent74/74 core comparison, with all
non-fingerprint public results unchanged from PR55.

Five private source receipts pass524 assertions across65 qualified byte-checked
windows. The harvest test additionally matches its independent8,192-case
exact-rational reference. New executables pass560,787 selection,1,558,299 worker,
1,919,104 harvest and1,931 composed-event assertions; the expanded lifecycle
executable passes12,863,448. Of156 existing simulation/app/persistence files,
154 remain literal-equal to `ea78b07`; the two existing lifecycle files only
append the new growth-driver operation. World/app/save implementations and old
rules/operations remain exact. All six guarded Original/earned inputs retain
SHA-256, size, mode and modification time. Fresh Debug industry/walker captures
were opened. Those are historical scripted SDL controls, not positive Original
Food Grower World or native human acceptance.

## Physical Food Grower integration audit (AGRI-02E)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build build --parallel 4 --target openemperor-original-grower-admission-tests
ctest --test-dir build --output-on-failure -R '^original-grower-admission$'
```

`original-grower-admission` is a **negative World/save control**. Independently
authored map/model fixtures pay for three Farmhouses and all five distinct Food
fields in each of Rules24/25/26. Real World ticks, canonical read/full restore
and deterministic continuation run without supplying synthetic movement8.
The test refuses nonzero Original quantity/work/cycle state for each crop via
full restore and atomic writer, unknown raw Grower/cargo/bin/counter/assignment/
history JSON, and the still unused Rule27/schema43 pair. Rejection preserves
World identities/funds, source bytes, canonical save and hostile overwrite target.
The historical two-kind Food state stays empty beside the sole Agriculture
ledger. There is no settlement in this control: it proves neither staffing nor
physical Original work, harvest, fire/path interruption or Farm-bin credit.

Current World, app, persistence, source rules, assets and tools retain their
exact baseline bytes; only the new test and its CMake registration are executable
changes. Run the complete registered Release, Debug and ASan/UBSan suites,
including historical Save/Recovery and the existing paid Food/material/water
controls. Keep Debug assertions active under sanitizers, with macOS leak
detection disabled and immediate UBSan failure. Reuse the existing build caches
and guarded output roots; serialize suite runs because some SDL controls share
fixed capture destinations. Do not infer an active Grower save from historical
F5/F9 or supplied-result component replay.

The private source checks are separate:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e/spawn/verify_spawn.py
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e/routing/verify.py
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e/identity/verify_identity.py
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e/yield/verify_live.py
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e/yield/verify_date.py
```

Their five receipts qualify733 assertions over87 bounded byte-checked windows
including overlaps. These are static source observations, not execution of the
Original binary or a positive World Grower test. The Original EXE, models/config
and explicitly supplied earned regression saves must retain hashes, sizes,
modes and modification times. Original files and private disassembly/reports
stay outside Git.

The [completion matrix](original-economy/agriculture.md#physical-food-grower-integration-and-completion-matrix-agri-02e)
lists every still-unimplemented positive World acceptance case. No Original
Actor26 World spawn, physical tending/harvest/return, accepted raw-bin credit,
active/loaded-Grower F5/F9/Recovery or native human acceptance is claimed.
Mill/FoodShop conversion is separate from these raw-chain gaps.

Validation completed on2026-11-16:358/358 Release,358/358 Debug and358/358
ASan/UBSan CTests, with identical registered names and zero skips. The new
five-field/three-generation admission control passes in all configurations.
The fresh independent core comparison passes74/74; its entire public report,
including source fingerprints, remains unchanged. All455 tracked production
source/resource/tool files are byte-identical to baseline `9880bfe`. Seven
guarded Original/earned inputs retain SHA-256, size, mode and modification time.
Fresh historical Debug field and walker captures were opened. These are
historical scripted/render controls, not Original Food Grower World or human
acceptance. AGRI-02E remains PARTIAL under the completion matrix above.

## Bounded World Grower navigation (AGRI-02E2)

```sh
cmake -S . -B .local/agri-02e2/build-debug -DCMAKE_BUILD_TYPE=Debug \
  -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build .local/agri-02e2/build-debug --parallel 4 \
  --target openemperor-original-grower-navigation-world-tests
ctest --test-dir .local/agri-02e2/build-debug --output-on-failure \
  -R '^original-grower-navigation-world$'
```

This test uses actual paid Rule26 Worlds with authored map/model fixtures and
real `World::tick` motion through the shared navigator. No movement8 is supplied.
It checks every Food field identity, the literal two-edge41-microstep trace,
actual phase10 cell commits, exact-equality and physical endpoint8, an independent
six-edge Farm-obstacle tie ending at121, paid Road04 cells with atomic current/
begun-edge road-removal refusal, full3x3 Farm exclusion, typed external
return endpoints, unknown source/occupancy/height/boundary refusal, and all
explicit unsupported-interaction requests. The mode17 policy's one-microstep
per World-tick binding is AUTHORED; this does not establish native Actor26 speed.

Current/begun claims refuse overlapping paid fields and irrigation atomically.
Actual future Farm geometry causes9→shared reroute→8, while a newly blocked
return endpoint causes committed-cell→9→10. Unknown future occupancy causes
9→Unsupported11. Source pause during the first or final begun edge preserves
its real cell commit and stops11 instead of granting8. Concurrent disjoint
motions compare complete state against independently restored/ticked Worlds.
Terminal equality tracks fill the shared58-channel budget without gameplay
IDs, stock or field work; overflow and new-courier construction are refused
atomically, and session IDs stay monotone across cleanup.

The transient snapshot guard is intentionally not a historical JSON field.
Active/retained sessions are refused by document creation, writer and restore;
existing save bytes remain unchanged. After terminal cleanup, schema42 bytes
and complete snapshots equal an independently ticked ordinary World. All five
fields retain zero Original work/quantity/harvest/Food authority. Keep
`original-grower-admission` as the unchanged historical24/25/26 no-origin control.
No new persistent Actor26, crop generation or Schema43 is admitted.

Run the complete Release, Debug and ASan/UBSan suites in **separate** task-owned
build/output roots. Use the supplied Original-data regression inputs read-only,
retain Debug assertions under `-g -O1`, and serialize suite runs because some
SDL capture destinations are shared. Refresh the independent74-case core
comparison with fresh matching archives after the reviewed additive World ABI
and new header pins. Confirm all non-fingerprint results remain exact.

The three private source verifiers are additional evidence, not World tests:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e2/predicates/verify.py
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e2/predicates/verify_region_absence.py
PYTHONDONTWRITEBYTECODE=1 python3 .local/agri-02e2/predicates/verify_movement.py
```

Their132 assertions cover28 bounded byte-checked windows including overlaps;
empty-land mapping additionally requires the qualified region-absence context.
An all-zero native height header is not an absence proof. The actual
[World acceptance matrix](original-economy/agriculture.md#bounded-world-grower-navigation-agri-02e2)
separates the implemented motion from unsupported native actor lifetimes,
regions/heights, interactions, autonomous spawn/work, raw return and native
human acceptance. Current menu/CLI games do not enable the C++ acceptance
session automatically. There is no new playable Food-production test command.

Executed on 2026-11-16 in the three task-owned build roots: Release 359/359 and
ASan/UBSan 359/359 passed without skips. The complete Debug run passed 358 cases;
its sole failure was the reviewed-header inventory test's missing new state
header. Adding that reviewed header preserved the drift/missing/symlink guards,
and the targeted contract rerun passed. All 359 unique Debug cases therefore
pass; the extended paid-road navigation case also passed a fresh Debug run.
Sanitizer Debug retained assertions with `-g -O1`, `detect_leaks=0` on macOS and
`UBSAN_OPTIONS=halt_on_error=1`. Fresh Debug and Release independent comparisons
each passed 74/74, with identical public reports and unchanged non-fingerprint
baseline fields. Seven supplied Original/earned-fixture inputs retained exact
SHA-256, size, mode and mtime. Fresh Farm and productive-walker captures were
opened for historical visual regression; they do not establish native Actor26
or human acceptance.

## Autonomous Food Grower World acceptance (AGRI-02E3)

```sh
cmake -S . -B .local/agri-02e3/build-debug -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS_DEBUG='-g1 -O1' -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build .local/agri-02e3/build-debug --parallel 4 \
  --target openemperor-autonomous-food-grower-world-tests
ctest --test-dir .local/agri-02e3/build-debug --output-on-failure \
  -R '^original-autonomous-food-grower-world$'
```

This is an actual paid Rule26 World acceptance scene with independent authored
map/model inputs. The shared source reader checks Map5/Header2, context5,
Properties6 and the source entry operands; no Original fixture bytes are copied.
Four paid houses earn24 residents and the Farm receives12 actual workers.
Every tested worker is dispatched by `World::tick` at due source phase31;
the test never calls `start_grower_navigation`, injects movement8 or assigns work.

Separate scenes cover all five Food types in their own growing slots, actual
cell commits, exact wait51, work0x40 and assignment clearing, actual empty
source return and complete actor/channel cleanup. A continuously enabled
controller completes two worker lifetimes. A longer physical return observes
native retainedCounter0/live1 and a real bounded-allocation refusal without
consuming another ID. An independent restored World replays complete actor,
assignment, work and navigation state against a third ordinary control.

Access tests remove/repair the actual unique Farm road; ordinary b7c distance
preparation admits land, so a removed road spur alone is not a failed access
proof. Real future Farm geometry causes retry/shared rerouting. Source pause,
paid workforce-priority loss, natural fire and new field-manager entries stop
work and drain claims safely. Multiple unresolved initial candidates and all
explicit exceptional-interaction requests refuse without invented scores or
actors. Sealed source mismatches, controller-only document/writer/restore guards
and exact post-cleanup schema42 bytes are checked. Historical Wheat/Millet
Food stays equal to the ordinary control; Cabbage controls remain Food0.

The focused Debug test passes. Full validation uses separate task-owned Debug,
Release and ASan/UBSan roots with supplied Original-data inputs read-only and
serialized SDL suites. Debug and sanitizer retain assertions under `-g1 -O1`;
this does not change gameplay. Refresh matching independent core comparisons
after the additive World ABI and source/provider fingerprints. Private source
receipts qualify307 assertions over52 byte-checked windows including overlaps;
they are source evidence, not physical movement or human acceptance.

Executed on 2026-11-16: Release and ASan/UBSan each passed 360/360 cases without
skips. The full Debug run passed 358 cases; its two irrigation visual-profile
failures exposed a timestamp-only fixture directory collision between parallel
processes. The test now reserves its directory atomically and owns only that
directory's cleanup. Both affected cases passed their parallel rerun, so all
360 unique Debug cases pass. This QA fix changes no asset or gameplay code.
Fresh matching Debug and Release independent core comparisons each passed
74/74; their public reports are identical, and all non-fingerprint baseline
fields/classifications remain unchanged. Seven supplied Original/earned-fixture
inputs retained exact SHA-256, size, mode and mtime. Fresh historical Farm and
productive-walker captures were opened and inspected separately from autonomous
Actor26/native/human visual acceptance. Leak detection remains disabled on
macOS; UBSan runs with `halt_on_error=1` and assertions remain active.

The [completion matrix](original-economy/agriculture.md#autonomous-tending-acceptance-agri-02e3)
keeps the unique-candidate/one-live-actor/same-slot context separate from native
concurrency, score/configuration lifetime and positive worker persistence.
Actor callbacks/microsteps per World tick remain AUTHORED. No normal game
enables the controller automatically; there is no harvest/Food-production or
native/human Grower visual acceptance claim.

## Autonomous field-cycle acceptance (AGRI-02E4)

```sh
cmake -S . -B .local/agri-02e4/build-debug -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS_DEBUG='-g1 -O1' -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build .local/agri-02e4/build-debug --parallel 4 \
  --target openemperor-autonomous-food-grower-world-tests \
  openemperor-autonomous-food-grower-field-cycle-tests
ctest --test-dir .local/agri-02e4/build-debug --output-on-failure \
  -R '^original-autonomous-food-grower-(world|field-cycle)$'
```

The explicit transient `AutonomousFieldCycleV1` test uses the shared controller,
source reader, World calendar and navigator. Independent authored map/model
fixtures supply paid Farm/field/house commands. Empty World ticks reach the
required slot; only then are the city and fields purchased. Regular immigration
earns24 residents and actual Farm staffing12. No actor, route result, field work,
harvest context, quantity or stock is injected.

Separate Wheat, Millet, Rice, Cabbage and Soy scenes prove quantity0 before real
tending51; literal work64→63 decay; first phase20 quantity157; actual end-slot /
subslot0 marks; due autonomous role2 allocation; actual shared cell movement and
field arrival; and25 subsequent eligible work invocations. The marked callback
then remains **BLOCKED** before mutation. Empty cancellation at the field is
explicitly not Return13, positive cargo or Farm credit. First-block latching
prevents further harvest allocation in that session while the field clock
continues to actual expiration. Counts retain field-quantity conservation;
history and actor cargo remain0. Ordinary historical Food/accounts stay exactly
equal to independent controls, including the unchanged Wheat/Millet adapter.

An independently restored second World replays complete transient state,
routes/cursors/waits/IDs against a third ordinary control. An actual source-road
cut during a begun harvest edge preserves and finishes that section before
cleanup; actor claims reject construction atomically. Source pause, paid
staff-priority loss and natural fire cannot substitute for completed work.
Multiple fields refuse admission, and the original tending policy retains its
same-slot fence. Active positive field quantity is refused by document creation,
writer, restore and Recovery without changing existing bytes/history metadata.
After cleanup, canonical schema42 and Recovery continuation match the ordinary
control exactly. Rule27/schema43 remain unused. Positive raw yield/Return13,
full-bin receipt/overflow and active-worker Save/Load remain **BLOCKED**, not
passing World cases; exact arithmetic/component tests are a separate tier.

Private source verifiers qualify the fresh Farm-WORD40 and single-candidate
harvest-factory trace, field/scheduler order, type/resource-veto distinction,
ordinary-map fertility recompute and dry120-cell irrigation branch. Actual
incoming PC/RC/normal FP state and other runtime numeric owners remain open.
Source evidence is distinct from paid World acceptance and native/human play.
The World tick/actor mapping, enabled-Food World scope and conservative
cancellation retain their explicit AUTHORED classification.

Executed on 2026-11-16 against the final field-cycle code: Debug, Release and
ASan/UBSan each passed361/361 cases without skips (213s,157s and709s). Debug
and sanitizer retain assertions with `-g1 -O1`; macOS leak detection is disabled
and UBSan uses `halt_on_error=1`. Both final independent core comparisons passed
74/74 and produce the same public report; all non-fingerprint historical
results/classifications remain unchanged. Seven supplied Original/earned-save
inputs retain exact SHA-256, size, mode and mtime. The two private source
verifiers qualify201 assertions over53 byte-checked windows including overlaps.
Fresh historical Farm and productive-walker regression captures were opened
and inspected; they do not establish new Actor26/native/human visual acceptance.
The positive raw-harvest definition of done remains BLOCKED/PARTIAL despite the
passing independent component and bounded World tests.

## Live harvest context tests (AGRI-02E5)

```sh
cmake -S . -B .local/agri-02e5/build-debug -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS_DEBUG='-g1 -O1' -DOPENEMPEROR_USE_SYSTEM_SDL3=ON
cmake --build .local/agri-02e5/build-debug --parallel 4 \
  --target openemperor-original-harvest-admission-tests \
  openemperor-autonomous-food-grower-field-cycle-tests \
  openemperor-autonomous-food-grower-world-tests
ctest --test-dir .local/agri-02e5/build-debug --output-on-failure \
  -R '^(original-harvest-context-admission|original-autonomous-food-grower-(world|field-cycle))$'
```

The new admission test uses the existing actual paid scene and the unchanged
autonomous tending/growth/mark/harvest movement pipeline. Each of the five
Food models reaches a real field arrival,24 later worker invocations and wait1,
then the actual25th invocation. Read-only preparation returns immutable
bindings and precise current refusal domains. Repeated inspection leaves
World, field, native actor, movement and IDs exact. The actual refusal audit
survives retirement; field quantity/work/history and cargo receive no harvest
mutation. A later retired-lifetime query cannot acquire another context.

Compile-time checks reject public/default/aggregate construction and assignment
of the sealed result, including construction from a free Pure-Rule context.
Source tests read the actual signed lowWORD of Header+8, including ignored
highWORD and negative controls. Separate real sealed map identities exercise
SHA mismatch, and historical model-source mismatch is refused by restore.
Due work checks model hash/difficulty, Farm/field/crop/assignment, actual
arrived track, Source region, construction fertility, Q/work/C and exact120-cell
dry observations. Missing FP control/state, fertility epoch, region/factor,
date/global/resource and arithmetic domain are reported individually.
Rice/Cabbage's event predicatefalse does not populate invented Event values.

Actual paid dry-query cases place a Ditch at the last radius5 corner, where119
supported cells precede refusal, and outside radius6, where120 cells remain
dry. A source-native800 cell and unsupported source regions3/-1 refuse with
the actual offending coordinate/value. A paid Pump overlay is tested after a
dry control whose intake water lies outside the120-cell neighborhood. Worker
stop at actual wait1 and a newly paid field revoke work before a callback.
Another actual scene cuts its free Farm port after the first natural tending
return and repairs it in end-slot/subslot14. The real subslot15 harvest dispatch
starts its two-edge route before expiration, then arrives after phase50 has
cleared the mark/quantity/assignment. The resulting actual state12/wait0 returns
`MissingHarvestMark`; its next invocation records the refusal without4000,
history or cargo. No callback, movement result, calendar or wait is injected.
Independent replay preserves the complete transient failure audit and exact
historical controls. Document/writer/restore/Recovery rejection retains existing
bytes; after cleanup schema42 and Recovery continuation match the ordinary
World. Existing pure marks/repeated-callback/narrowing/carry/overflow vectors
remain separate from actual World resource acceptance.

The source receipts qualify the complete ordinary native Actor26 prefix after
the last timing call, actual startup/save/restore FP groups, Properties
preservation and later Play reload, date seed/update, fertility and region
owners, and Rice/Cabbage event vetoes. The precise remaining RC/FP capture plan
is maintained in the [source contract](reverse/original-agriculture-source-contract.md#live-harvest-context-admission-agri-02e5).
That hardware-breakpoint plan has not been executed. No Original process,
current FP environment or positive native harvest is inferred from these static
checks. Positive World callback/history/C remain BLOCKED/PARTIAL until actual
live numeric admission is available.

Executed on 2026-11-17: complete Debug, Release and ASan/UBSan suites each
passed362/362 cases without skips (160s,149s,703s). Debug/sanitizer retain
assertions with `-g1 -O1`; sanitizer uses `detect_leaks=0` on macOS and
`UBSAN_OPTIONS=halt_on_error=1`. Final independent Debug and Release core
comparisons each passed74/74, produce identical public reports and retain every
non-fingerprint baseline result/classification. The reviewed additive ABI now
pins15 headers and74 source fingerprints. Seven supplied Original/earned-save
inputs retained exact SHA-256, size, mode and mtime. Static source receipts
qualify238 assertions over86 byte-checked windows including overlaps. Fresh
historical Farm and productive-walker captures were opened and inspected.
Those regressions do not establish native/human Harvest acceptance. The full
positive-context/callback/Cargo definition of done remains BLOCKED/PARTIAL.

## Agriculture calendar and season observations (AGRI-06)

```sh
cmake --build build --parallel 4 --target openemperor-original-season-rules-tests \
  openemperor-agriculture-calendar-world-tests openemperor-season-calendar-presentation-tests
ctest --test-dir build --output-on-failure \
  -R '^original-(season-rules|agriculture-calendar-world|season-calendar-presentation)$'
```

Pure tests independently enumerate the nine reference plants' raw slot masks,
callback suppression and work-byte boundaries, including Hemp's unsuppressed
callback and Lacquer's unmatched end. Food delegates the existing `CropRules`.
World and presentation tests exercise paid construction, multiple elapsed
calendar cycles, boundary restores, pause/speed/step, operation and water facts,
actual retained production, locked crops and deterministic continuation.
Reference slot queries grant no crop work or harvest. Full seasonal production
and native human acceptance remain separate completion conditions.

AGRI-06 validation on2026-11-15 passed348/348 Release CTests with zero skips,
plus13/13 focused checks in each Debug and ASan/UBSan configuration. macOS
LeakSanitizer was excluded. The new pure rules passed4,200,456 checks. The paid
mixed-city test completed19,584 ticks, two full cycles, with actual Food/House
consumption, material Grower returns, water/pause/fire observations and exact
disk/Recovery continuation. The scripted SDL test passed boundaries, input and
pure frames. All nine1280/1600/1920 captures were opened and inspected. Fresh
independent core parity passed74/74 cases with unchanged non-fingerprint public
results. Of95 existing simulation/persistence paths,94 remain literal-equal to
merged AGRI-05. `World.h` adds one include and two const observations. The fresh
private Original-file guard passed66 source assertions across9 windows.

## Production evidence queries (OE55)

### Hunting and fishing components (AGRI-05)

The read-only inspector exposes verified source rules alongside the selected
model's raw columns through separate selectors.

```sh
cmake --build build --parallel 4 --target openemperor-model-inspect \
  openemperor-original-harvest-rules-tests openemperor-original-fishing-rules-tests
build/openemperor-model-inspect /path/to/emperor \
  --harvest-source 31 --harvest-source 33
ctest --test-dir build --output-on-failure \
  -R '^original-(harvest-rules|fishing-rules|model-inspector-cli)$'
```

`OriginalHarvestRulesTests.cpp` checks exact identities, staffing tiers and
capacity headroom, byte/signed-WORD counter order and wrap, supported raw receipt
effects and ordinary cart debit. All65,536 source selector values exercise the
proved initial-prey mapping. `OriginalFishingRulesTests.cpp` checks every Quay
orientation and extra dock claim, coordinates/overflow, all256 navigation bytes,
the distinct origin-flood and boat-distance predicates, exact caller-supplied
attribute planes and perimeter membership. Source planes remain immutable.

The inspector CLI suite uses independent model-only data with deliberately
different costs, employees and raw Resource columns. It verifies atomic sparse
queries, malformed/duplicate selectors, UTF-8 failure, all four Quay shapes,
explicit source evidence and locked gameplay/conversion/clock flags. Existing
default and `--building` JSON have literal expected controls. The new selector
reads model data and reports facts from the documented pinned Original revision.

Positive Hunter/Boat World-to-House acceptance remains blocked by the exact
ecology, source navigation, eligible callback, unit and quality/transport gates
in the [component matrix](original-economy/agriculture.md#hunting-and-fishing-component-matrix-agri-05).
Run the complete Release suite plus focused Debug and ASan/UBSan checks. Keep
their results distinct from real-asset rendering and native human acceptance.

AGRI-05 validation on 2026-11-15 passed345/345 Release CTests with zero skips,
and9/9 focused checks in each Debug and ASan/UBSan configuration. macOS
LeakSanitizer was disabled. The new pure tests passed182,487 harvest checks and
671 fishing checks. The inspector suite passed13 methods, and the real model
query resolved both source types with their independent Fish/Meat bindings.
Fresh independent core parity passed74/74 cases with all existing non-fingerprint
public results literal-equal. A direct comparison with merged AGRI-04 confirmed
121 gameplay, persistence and app source files byte-for-byte equal. Existing
generation/save/irrigation/plantation tests ran in the complete Release suite.
All five private investigation receipts passed their Original-file guards.
Playable new Hunter/Boat chains and native human acceptance remain open in the
completion matrix.

The existing read-only model inspector accepts repeated sparse Building IDs:

```sh
./build/openemperor-model-inspect /path/to/emperor --building 193 --building 195
ctest --test-dir build --output-on-failure -R '^original-model-inspector-cli$'
```

Queries report raw labels and Cost/Employees/Resource columns with the complete
source fingerprint. They do not infer commodity codes, recipes, footprints,
field ownership, periods or World admission. Missing rows reject the entire
query; invalid/duplicate IDs fail before loading, and unrepresentable UTF-8
observations fail without partial JSON. With no query, the provenance report is
unchanged. The CLI test uses independently authored sparse input only. The
[production gap register](original-economy/oe55-production.md) separates current
paid adapters from unsupported additional chains; research is not paid gameplay
acceptance. Run the complete suite and relevant Debug/sanitizer cases as well.

## Physical Theatre-to-House Music (OE57)

Run `original-venue-house-service-world`, `original-venue-house-service-save`,
`original-venue-house-service-menu`, `original-venue-house-service-view` and
`original-venue-house-service-cli` beside all Rule22 tests, the full Release suite and focused Debug/ASan/UBSan
service, housing, model, input, persistence and historical tests. The authored
fixtures earn residents and staffing through paid commands and ordinary ticks.
Check four eligible full-staff callbacks after real Music input and after real
return, distinct lifetime/channel identities, actual House96 assignment,
current-input expiry/refusal, source pause/staff loss/natural fire, complete
footprints, road cut/begun-edge/wait/paid repair and real return/retirement.

Schema39 negatives include exact generation/markers, first and current Music
proofs, compacted minimum travel, per-source/global identity/sequence order,
shared simultaneous model workforce, actual fire timelines, forged arrivals,
active routes, all embedded House evaluation histories, funds and live model/map
identity. Refusal preserves the prior World and canonical file bytes. Never
weaken older schema admission or compare only a digest summary.

The new Save binary supports separate `--create OUTPUT [TICKS]` and
`--restore INPUT OUTPUT [TICKS]` processes, only under fresh `.local/oe57/` paths.
Compare whole canonical SaveDocuments at0/103 ticks. The paid Xia integration
must additionally earn at least five occupied Houses, two School→Theatre inputs,
a completed physical Theatre→House→Theatre lifecycle and at least20400 actual
continuation ticks. Preserve independent full Creator/Restore and Recovery/F5/F9
bytes, Rule22's actual-source regression, schemas1–38 and Rule18 Golden City.

Open every new scripted-SDL capture:1280×800,1600×900,1920×1080 at1×/2×/4×,
actual outward/returning actor foot and picking, source and House-Visits Inspectors,
menu controls, scrolling, clipping and explicit authored fallback presentation.
One hundred pure frames must retain the twelve authority/preparation counters
at zero. Software SDL is separate from native human acceptance and complete
Original parity. The [OE57 assessment](original-economy/oe57-venue-house-service.md)
records actual runs, counts and remaining limits; a finite paid sample is not
continuous supply, sustainable profit or Original roaming parity.

## Music performers and Theatre venues (OE56)

Run `original-music-venue-world`, `original-music-venue-save`,
`original-music-venue-menu` and `original-music-venue-view` beside the complete
Release suite and relevant historical culture, service, housing and model tests.
The new tests use authored source inputs and real paid World commands. Check
attempt versus actual spawn, unique Performer IDs, one-way movement/retirement,
actual venue arrival and 32-duration expiry, conservation of money, and the
absence of a House Music96 effect. Keep historical Rule18 Golden City and
schemas 1–37 exact; new markers or culture state must not enter older saves.
Include nonzero signed Music School model-DES fields in complete restoration
checks. The School's inherited physical influence must survive culture
ownership; Theatre75 is not a new DES source or a House Music visit.

The Save target supports independent `--create OUTPUT [TICKS]` and
`--restore INPUT OUTPUT [TICKS]` processes with fresh `.local/oe56/` paths.
Compare the entire canonical documents at zero and 103 continuation ticks.
The registered Save test separately covers active, arrived and expired state,
source binding and Recovery.
The [culture/venue contract](original-economy/oe56-culture-venues.md#reusable-validation)
gives commands and refusal expectations. Open the MenuSession/SandboxView PNGs:
inspect the actual actor foot/direction and selected identity, complete 4×4
claims, aperture/Inspector clipping and authored fallback labels at the tested
window sizes and 1×/2×/4×. An owned RGBA target is read before Present. Confirm
pure frames keep all twelve preparation/authority counters at zero. Scripted
SDL, native delivery, human acceptance and complete Original parity remain
separate gates; the new native/human checks are NOT_RUN. Repeat focused Debug
and ASan/UBSan checks without changing old timeouts or tolerances.

## Authored finite land trade (OE54)

Run `authored-land-trade-world`, `authored-land-trade-save`,
`authored-land-trade-menu` and `authored-land-trade-view` alongside the complete
suite. Fixtures buy roads, two Warehouses and production using actual commands;
they do not inject stocks or grants. The World test audits every transaction
phase, paid own-production exports, prepaid imports, finite offers, headroom,
road cuts/repair and hostile restores. Save CLI `--create OUTPUT [TICKS]` and
`--restore INPUT OUTPUT [TICKS]` use fresh ignored `.local/oe54/` outputs for
independent complete-document comparisons. Menu/View write owned software
captures; open them and distinguish scripted SDL from native/human acceptance.
See the [OE54 contract](original-economy/oe54-trade.md).

## Authored source-cell ramps (OE53)

Run `source-cell-ramp-world`, `source-cell-ramp-save`, `source-cell-ramp-menu`,
`source-cell-ramp-rendering` and `source-cell-ramp-view` beside the full suite.
The World/Save tests use paid authored inputs; the actual SandboxView test
prepares four signed/oriented original-format authored maps and reserves a new
private `.local/oe53/view-*` directory. It writes36 software PNGs through an
owned RGBA target before Present. Open those captures; synthetic pixel checks
and SDL events do not establish native or human acceptance. The Save test
provides separate `--create OUTPUT [TICKS]` and `--restore INPUT OUTPUT [TICKS]` modes
under fresh `.local/oe53/` paths for full-document continuation comparisons.
See the [OE53 contract](rendering/oe53-terrain-integration.md).

<a id="original-building-visuals-and-farmfield-boundaries-oe52oe60oe605"></a>

## Original building visuals and farm/field boundaries (OE52/OE60/OE60.5/OE61)

`original-building-visual-profile` checks authored inputs, atomic source/metadata
refusal, native Type30 geometry and deduplicated budgets. Schema1 retains the
historical ten native roles; schema2 explicitly selects twelve native bodies
and three fallback-only fields. Schema3 adds the exact authored selector
`authored-farm-progress-six-canonical-0-v1` and six ordered original images per
field role. Check all stage boundaries, invalid progress, unknown schemas,
missing/duplicate roles, mixed native/fallback keys, historical native-field
refusal, wrong crop/offset/geometry, animated payload refusal, incomplete last
payload, the two farm registrations, shared physical-image reuse and the exact
combined budget boundary. Static lookup never implicitly selects a field stage.
Schema4 has exactly23 roles: the same15 historical rows plus seven existing
Industry identities and Ancestor214. It adds no animation or stock/lifecycle
selector. Check that historical schemas1/2/3 still require exactly10/15/15 rows,
reject later identities and retain their37/39/56-image pools with the current
28-image core/House prefix. The current schema4 pool is64 images/5,534,168 RGBA
bytes. Source registrations, complete pixels, each actual side, atomic failure,
physical deduplication and the unchanged64MiB boundary are checked independently.
Its `-real` companion
uses the explicitly configured `OPENEMPEROR_ORIGINAL_MODEL_TEST_ROOT` and the
actual copied application resources. `original-building-selection-wiring`
checks automatic/custom/fingerprint precedence without claiming pixel acceptance.

Set `OPENEMPEROR_OE52_PAID_TEST_SAVE` to an explicitly supplied earned
Rule18/schema34/policy3 Xia save to register
`original-building-paid-production-view`. The complete66-body/46-courier city is
required; there are no original-data fixtures in Git. The test reserves a new
private output for each invocation; set
`OPENEMPEROR_ORIGINAL_VISUAL_OUTPUT_ROOT` to a fresh parent under `.local/oe61/`
to preserve closed earlier evidence. Historical OE52/OE60/OE60.5 output parents
remain supported. The immutable66/46 city now covers18 native bodies and its two
actually bought field kinds:180 size/zoom cases at1280×800/1600×900/1920×1080
and1×/2×/4×. Normal ground-owner selection remains distinct from the explicit F1
full-body/alpha probes. Each newly mapped body must expose an actual visible
source pixel strictly above the complete projected footprint, select its paid
BuildingId, click through a transparent point and display the prepared SG3
record in the Inspector. A fresh submitted F1 frame is required at all nine
size/zoom combinations. Readback uses an owned RGBA target before Present.
Open every generated PNG;
its `report.json` deliberately leaves visual review and native/human acceptance
unconfirmed. Complete World, F5/F9 bytes, historical profiles, F4, failed optional
replacement and all twelve pure-frame counters remain separate assertions.

Set `OPENEMPEROR_OE61_PAID_TEST_SAVE` to an independently preserved, normally
purchased68-body/48-channel extension that also contains Smelter39 and
Bronzeware42. It registers `original-building-industry-production-view`; the
original66/46 fixture is never rewritten. The extended test covers all20 static
body roles plus its two field kinds,198 size/zoom cases. Direct invocation is:

```sh
build/openemperor-original-building-visual-view-tests \
  /path/to/emperor "$PWD" /explicit/paid-68.save.json \
  "$PWD/.local/oe61/manual-view" --extended-paid-city
```

For an actual before/after comparison, compile this same test TU against the
frozen baseline headers/runtime and run it with the baseline metadata and
`--extended-paid-city --baseline`. Preserve the source, binary, libraries and
complete input SaveDocument fingerprints. The new eight roles must then remain
historical authored markers. Compare the matching report rows' complete World,
camera, aperture, selected ID and F1 state before comparing pixels; an F4 or
no-tail run of the new renderer alone is not a baseline binary. The
[OE61 contract](rendering/oe61-original-building-visuals.md) records the current
source/acceptance boundary alongside the historical
[OE52 assessment](rendering/oe52-original-visuals.md) and
[OE60 contract](rendering/oe60-original-farm-visuals.md).

```sh
ctest --test-dir build --output-on-failure -R '^original-(building-(visual-profile(-real)?|selection-wiring|paid-production-view|industry-production-view)|field-paid-growth-view|production-(world|view|save)|industry-(world(-real)?|save)|market-(transport|save)|fire-protection-(world|save|real)|food-(world|save)|hemp-(world|save)|house-visual-production-view)$'
```

`original-field-paid-growth-view` needs only the configured original-data root,
not the earned-city fixture. It retains the normally paid Xia/Normal Rule18
starter, buys a second Food Farmhouse, Wheat field and worker Houses through
normal commands, and observes all80 existing parent progress values for all
three crops. Its162 size/zoom/stage cases use owned-target readback;18 representative
PNGs show every crop/stage at1280×800/4× with the actual authored-stage Inspector
details. Check exact source pixels, ordinary opaque/transparent pointer probes, F4, ten real
ticks of a normally paused Wheat Farm, resumption, actual harvest, complete
F5/F9 equality and all twelve pure-frame counters. Open the images separately.
The original per-field quantity, variation and calendar/work state remain
outside this explicitly authored six-stage mapping.

Adjacent-field order checks must derive projected positions independently from
the actual paid Field cell, source height and complete Farm footprint. Require
real source-alpha overlap witnesses that the old front-cell painter overwrote,
then verify the Field pixel at1×/2×/4×. Ordinary clicks must retain ground-owner
selection; explicit F1 diagnostics with a fresh submitted frame must pick the
visible Field alpha at the same overlap point. Earlier ordinary pointer probes
alone do not establish that F1 result. Do not derive expected
positions from `original_building_visual_diagnostic().image_origin` or merely
search for any still-visible pixel. The synthetic building-depth cases also
protect front neighbors and preserve historical keys when all four neighbor
constraints cannot be satisfied. Check that preparation follows placement,
layout revision and F9 without per-frame neighbor scans or new asset work.

Additionally compare the existing longer paid Farm exercise, including loading,
arrival and natural source fire. Farm bodies must remain825/793, while fields
must use only their actual paid parent's progress. Compare full Funds, IDs,
workers, progress, stock, cargo, reservations,
conservation and SaveDocument bytes against a freshly built previous engine.
Use actual F5/F9 and a separately launched restore process. Full Release,
focused Debug/ASan/UBSan, historical Rules1–23/schemas1–39, Rule18 Golden City
and Rule22/23 culture checks remain required. Native/human acceptance is separate.

## Rule19 safe demolition

The explicit Rule19/schema35 slice has focused tests
`original-safe-demolition-world`, `original-safe-demolition-save`,
`original-safe-demolition-menu` and `original-safe-demolition-view`. Run them
alongside the complete historical suite; Rule18 saves remain schema34 and never
acquire a retirement journal. The view test accepts `--capture NEW_DIR` for
actual scripted SDL PNGs at 1×/2×/4×; open the generated images. Scripted event
delivery does not establish native or human acceptance.

`openemperor-original-safe-demolition-save-tests --create
.local/oe51/NEW/creator.json` earns a paid, drained Clay removal and an empty
House removal. In separate processes use `--restore INPUT NEW_OUTPUT [TICKS]`
to check complete canonical bytes at zero ticks and independent continuation.
Inputs and outputs must be explicit private paths; existing outputs are refused.
See the [OE51 contract and measured evidence](gameplay/oe51-demolition.md) for
the bounded type matrix, refusal cases and required long-window comparison.

## Rule16, Rule17 and Rule18 dispatch experiments

OE48 adds legal paid planning controls and fire inspection to this QA launcher,
without a new engine generation. Select `--rule 18 --diagnosis oe48 --variant
lean-med --paid-strategy oe48-watch-phase1-third-food-three-markets` for the
measured plan. Every output must be a fresh strict descendant of ignored
`.local/original-economy/oe48/`; preserve the original installation and earlier
proofs read-only. Create and independently resume from the complete seed using
`--expected` for the creator result and `--tick-digests sha256` in both processes.
The full creator digest CSV must be available beside the expected result when
the replay compares its endpoint. Render the earned saves using explicit
`--mode render --rule 18 --diagnosis oe48 --resources ABS`, then actually inspect
the PNGs. The [OE48 assessment](original-economy/oe48-citywide-fire-reliability.md)
separates full-state/byte equality, actual fire/Food events, scripted software
SDL and native human acceptance. Historical test fixtures with source-relative
private paths require a contained authored source mirror when preserving an
earlier proof tree; compile and run there, with an explicit read-only data root.

OE47 adds the separately selected Rule18/schema34 Food contract. Run
`original-deadline-food-world`, `original-deadline-food-save` and
`original-deadline-food-menu` alongside the historical dispatch/save/menu/CLI
tests below. Its actual paid creator/restore/view checks use the same launcher
with explicit `--rule 18 --diagnosis oe47`, a fresh strict descendant of ignored
`.local/original-economy/oe47/`, and the exact selected paid strategy. The
[OE47 assessment](original-economy/oe47-food-reliability.md) records all controls,
actual deliveries, per-House tradeoffs and the distinct acceptance statuses.
Historical modes retain their original output boundaries and generation checks.

OE46 adds the separately selected Rule17/schema33 service contract. Its focused
tests are `original-deadline-service-world`, `original-deadline-service-save`,
`original-deadline-service-menu`, `original-menu-session-flow`,
`original-menu-successor-flow`, `original-economy-cli` and
`original-elite-desirability-guards`, alongside all historical Rule16 tests below.
The [OE46 assessment](original-economy/oe46-citywide-reliability.md) retains the
actual paid windows, complete independent restore/digest checks, conservation,
production SandboxView captures and separately labeled human acceptance.

Rule16/Policy3/Schema32 is an explicit authored experiment, selected through
**D Deadline-aware fire dispatch** or `--original-deadline-fire-dispatch` in the
normal application. It has separate create/restore APIs and exact marker
`authored-deadline-fire-dispatch-v1`; its inherited market/cardinal markers and
live source-bound model/terrain remain mandatory. Rules1–15, general defaults,
physical movement/fire times, model values, costs and limits stay exact. Only
real Inspector arrivals grant protection. The separate paid gameplay check in
the [OE45 assessment](original-economy/oe45-fire-coverage.md) holds Elite17 for
20400ticks with400/400 current needs, zero target fire/devolution/vacancy and
positive operating cashflow; this finite result does not follow from unit tests.

With a configured build, the focused contract/save/menu/CLI checks are:

```sh
cmake --build build --parallel 2 --target \
  openemperor openemperor-elite-desirability-acceptance \
  openemperor-deadline-service-world-tests openemperor-deadline-service-save-tests \
  openemperor-deadline-inspector-world-tests openemperor-deadline-inspector-save-tests \
  openemperor-inspector-coordination-world-tests openemperor-inspector-coordination-save-tests \
  openemperor-original-economy-rule-gate-tests openemperor-original-menu-session-tests
ctest --test-dir build --output-on-failure -R '^(original-deadline-service-world|original-deadline-service-save|original-deadline-service-menu|original-deadline-inspector-world|original-deadline-inspector-save|original-inspector-coordination-world|original-inspector-coordination-save|original-economy-rule-gate|original-menu-session-flow|original-menu-successor-flow|original-economy-cli|original-elite-desirability-guards)$'
```

Repeat the relevant suite in independent Release, Debug and ASan/UBSan builds
and retain their actual source/build identities. New-generation roundtrips do
not replace historical canonical-byte checks, independent creator/restore
processes, road-cut/repair and begun-edge checks, source-fire/pause cases or
hostile save/accounting/route refusals.

The paid source-integration runner requires the pinned Xia/Normal installation
contract; it rejects different source identities instead of substituting data.
Each output below must be a fresh strict descendant of ignored
`.local/original-economy/oe45/`, disjoint from the original installation. Choose
a new example label on every repetition. Commands perform ordinary paid
purchases and World ticks; they never inject a save snapshot or grant stock.

```sh
binary="$PWD/build/openemperor-elite-desirability-acceptance"
data="/path/to/data"
proof="$PWD/.local/original-economy/oe45/example-01"

"$binary" --mode create --rule 16 --diagnosis oe45 --tick-digests sha256 \
  --variant lean-med --paid-strategy oe45-grid-watch-near --search-ticks 40000 \
  --data "$data" --output "$proof/creator"

"$binary" --mode resume --rule 16 --diagnosis oe45 --tick-digests sha256 \
  --variant lean-med --paid-strategy oe45-grid-watch-near \
  --data "$data" --input "$proof/creator/seed.save.json" \
  --expected "$proof/creator/result.save.json" --output "$proof/replay"

"$binary" --mode render --rule 16 --diagnosis oe45 --variant lean-med \
  --data "$data" --resources "$PWD/resources" \
  --input "$proof/creator/result.save.json" --output "$proof/render-final"
```

The creator records an actual paid 16→17 transition only if it occurs; then it
observes exactly 20,400 further ticks and 400 actual phase39 inputs. A failed
search/window stays failed. The independent resume compares every in-range
complete creator checkpoint and final canonical SaveDocument bytes, with
Recovery checked separately.

The optional `--tick-digests sha256` flag shown on create and resume is restricted
to explicit OE45 Rule15/16 simulation. It records the initial state and every
ordinary post-tick state as a SHA-256 digest of complete validated saved authority,
including the full fire journal. Instrumentation stays in the external QA runner;
there is no normal World tick/frame hook. With the flag selected, resume requires
the creator's bounded digest CSV, consecutive ticks and an exact complete CSV
comparison over the inclusive restored-begin through replay-end subrange. A
missing tick, malformed row, mismatch or exhausted digest budget fails the check.
Creator and replay may start at different ticks; every state in the observed
subrange must match. `oe45-state-digests.json` records the enforced comparison
beside `oe45-state-digests.csv`. This per-tick digest gate remains separate from
the full checkpoint/Recovery SaveDocument-byte gates and gameplay outcomes.

The deadline world test also includes a fully paid return-blocking regression:
one earlier-deadline short visit and real return allow the longer visit to
arrive before its fire expires. It observes both actual arrivals and an exact
restored continuation, while historical Rule15 keeps its original order.
Rules13–15 retain their existing contracts; this bounded regression does not
prove stable Elite17 retention or universal scheduling fairness.

Render uses the actual saved state and production SandboxView, including the
bounded sizes/zoom/inspector/F5/F9 matrix. If a genuine
`first-success.save.json` was produced, render that file to another fresh output
to inspect entry separately. Open the PNGs before claiming visual acceptance;
scripted software SDL remains separate from native macOS delivery and human play.

Read `report.json`, `retention-metrics.json`, `city-metrics.json`,
`transport-metrics.json`, `oe45-fire-coverage.json` and `oe45-outcome.json`
together. Keep entry, actual fire duration, current needs, occupancy,
devolutions, goods/Food conservation, operating tax minus all installed upkeep,
minimum Funds and effects on the other twelve homes separate. Dispatches,
reserved cargo and predicted arrival times are not delivered protection,
goods or service. A finite class-neutral selection test does not establish
universal fairness or a successful city retention window.

## Original-map start checks

For a bounded original-map start and paid transport fixtures:

```sh
sh tools/test_map_playability.sh /path/to/emperor "Chang-an Zhou"
sh tools/test_map_playability.sh /path/to/emperor Handan
sh tools/test_map_playability.sh /path/to/emperor Badaling
```

Run one at a time. The launcher builds the current Release app and creates a
fresh ignored test root. New Sandbox uses City-v16 rule 4/policy 2 and Empty
City: scenery with zero Sandbox buildings, residents or walkers is expected.
Its optional A–E technical saves retain historical rule 3/policy 1. Load
`B-paid-courier` and press Space for a real Clay trip, or `C-paid-supply` for
the paid compact starter. An unavailable exact map or legal fixture reports
its preparation error rather than substituting a fabricated map. These finite
checks establish technical behavior, not full map or human acceptance; use
[road diagnostics](road-connectivity-diagnostics.md) to inspect a concrete route.

## Inspector layout regression

The registered `inspector-layout` test checks the shared layout at 1280×800,
1600×900 and 1920×1080 with UI scales 1 and 2, both document orders, large
lists, long wrapped hints and small resize bounds. `sandbox-software-view`
exercises actual production row selection, clipping, scroll limits and press
cancellation with a 34-building World. Run these alongside the existing
`sandbox-input-reliability`, `original-house-inspector-view`, operation/demolition,
modal and save-view checks when changing inspector geometry.

`original-production-view` selects paid Warehouses and Markets after physical
Ceramics deliveries. It checks every displayed local Goods/material quantity,
the existing Market Food account, inventory-first ordering and first-row
visibility, and snapshot equality across selection and inspection.

For the optional private OE41 reproduction, build
`openemperor-system-playtest-acceptance` and run its `--inspector-layout` mode
with DATA, RESOURCES, a fresh app root, a fresh capture directory and the explicit
paid checkpoint. Both output paths must be below `.local/oe42/`. Accepted inputs
are the existing `.local/oe41/run-01/journey-create-02/journey.save.json`
(Rule14/Xia/tick901, Market7) and the documented
`.local/original-economy/oe40/run-01/gate-c-release-lean-med-02/first-success.save.json`
(tick7333, 65 paid buildings including FireWatch). The diagnostic loads a working
copy through MenuSession; original input bytes remain protected. For example:

```sh
cmake --build build --target openemperor-system-playtest-acceptance
./build/openemperor-system-playtest-acceptance --inspector-layout \
  /path/to/emperor "$PWD/resources" \
  "$PWD/.local/oe42/check-app" "$PWD/.local/oe42/check-captures" \
  "$PWD/.local/oe41/run-01/journey-create-02/journey.save.json"
```

The matrix uses actual SDL window resizes, camera zooms 1/2/4, ordinary list/body
selection and wheel events in production SandboxView. It checks complete row
reachability and World equality, compares permitted operation clicks with the
same commands on an independent reference World, then restores the full saved
checkpoint. F5/Step/F9/F5 must reproduce canonical document bytes. Open the
captured top/end views and review text, fixed controls and hints before recording
visual acceptance. Scripted SDL/software evidence does not complete the separate
[human input checklist](testing-input-acceptance.md).

## Manual play and persistence

Use a separate test root so the exercise leaves personal settings and saves alone:

```sh
./build/openemperor --data /path/to/emperor --app-root "$PWD/.local/manual-test"
```

1. Create a supported city through the normal menu. Record the chosen profile
   and rules. A prepared starter must spend its normal budget without free goods,
   extra funds or unexplained simulation progress.
2. Observe actual deliveries, Service arrival and fully supplied House demand.
   Check treasury changes against construction, tax and maintenance rather than
   treating a moving walker or current stock count as proof of complete supply.
3. Expand using earned funds. Pause/resume a producer and change a permitted
   workforce priority; inspect workers, stocks, progress and active trips.
4. Save a test copy, remove a future road segment, observe safe waiting or
   rerouting, and repair it. Cargo and reservations must remain coherent.
5. F5 save, quit the whole application, restart the same build and load the save.
   It must open paused with the saved tick, funds, buildings, goods, population,
   operations, identities and active transport intact, then continue normally.

For safe demolition, use a disposable City-v11 rule-4 save. An older rule-3 save
requires **Load Sandbox → Enable demolition in a copy**; ordinary loading must
retain the old rule and leave its source bytes unchanged. Cancel Demolish once,
then remove an empty building and rebuild with a new ID. House removal must
remove its residents/workers. A stocked Warehouse must remain blocked: stop
upstream production, drain it through ordinary delivery/demand and wait for
trips to return before removal. Repeat with a drained Market, then save, fully
restart and verify deleted IDs stay absent. Demolition gives no refund.

The detailed [human input checklist](testing-input-acceptance.md) covers camera,
zoom, picking, drag cancellation, focus/layout/modal boundaries and Service
overlays. Keep its human results separate from queued SDL events and software
pixel checks. Report **NOT RUN**, **PASS** or **FAIL** for the observed scope.

## Packages and failure reports

`tools/package_macos.sh` builds and checks the local development app; see
[macOS packaging](macos-packaging.md) for dependency, relocation, signature and
resource rules. A local package check is not a published release, notarization,
Finder/Gatekeeper acceptance or an independent clean-Mac test.

Report exact steps, expected/actual behavior, the recorded version domains and
terminal errors. An affected OpenEmperor JSON save can make a failure reproducible.
Never attach original maps, SG3/.555 files, installers or decoded game images.
Review [known issues](../KNOWN_ISSUES.md) before interpreting a new result.

## AGRI-04 irrigation graphics and UI

Rule26/schema42 must be selected explicitly. The regular menu offers
**G Agriculture Irrigation (rule26)**. The historical A Agriculture choice and
`--original-agriculture` retain Rule25/schema41. An equivalent explicit launch is:

```sh
build/openemperor --data "$PWD/.local/gog-extracted/app" \
  --sandbox Cities/Xia.map --sandbox-rules sandbox-city-v16 \
  --original-irrigation
```

Use the map's actual relative path if the installation uses a different filename.
A fresh Rule26 save has its own generated target; no schema40/41 target may be
silently overwritten or migrated. Test exact42 manual save/load and Recovery,
as well as refusal of old/mismatched contracts.

Build the irrigation targets in the configured Release, Debug and sanitizer
trees, then run their registered checks.

```sh
cmake --build build --parallel 2 --target \
  openemperor-original-irrigation-rules-tests \
  openemperor-irrigation-world-tests openemperor-irrigation-save-tests \
  openemperor-irrigation-visual-tests openemperor-irrigation-presentation-tests
ctest --test-dir build --output-on-failure -R 'irrigation'
```

`IrrigationVisualProfileTests.cpp` uses independently authored SG3/555 pixels.
It checks the complete36-Ditch/four-Pump static atlas, distinct wet/dry identities,
four physical orientation bindings, native geometry and anchors, bad pins and
paths, missing/duplicate/direction errors, budget refusal, physical deduplication
and atomic retention of the prior image pool. Repeated prepared selection must
perform zero file/decode/upload/World/navigation work. Its optional Original-data
check uses the production loader and requires exactly40 unique records totaling
762,008 logical RGBA bytes within the unchanged combined64 MiB budget:

```sh
build/openemperor-irrigation-visual-tests \
  "$PWD/.local/gog-extracted/app" \
  resources/compatibility/gog-derived-2.0.0.2-en-assetset-1/irrigation.json
build/openemperor-irrigation-presentation-tests --real \
  "$PWD/.local/gog-extracted/app"
```

`IrrigationPresentationTests.cpp` drives ordinary SDL actions against independent
source geography and positive paid model inputs. It checks visible action/hit
agreement at800×600,1280×800 and1920×1080; all four shared Pump rotations; actual
paid pointer construction; cancellation and actual-release commit of a bounded
Ditch drag; staffing-dependent supplied water; Pump inspection; wet/dry overlay;
physical Ditch removal and disconnected drying; exact42 F5/F9; and20 repeated
render frames with an unchanged World and zero resource/navigation counters.
Its Original-asset option changes only the two General files used for pixels.
Those read-only inputs are copied into a temporary fixture under ignored
`.local/agri-04/presentation/`, then removed. Captures remain there; **open and
inspect** the dry, wet-overlay and cut images. Source-image selection, scripted
SDL delivery, native delivery and human acceptance are separate results.

For a human playtest: choose the explicit irrigation mode, build a Pump with
Shift-P, rotate with R, and inspect the blue intake-cell outline. A missing
required water cell must refuse construction. Build a connected Ditch with
Shift-D and earn real workers from paid, road-connected Houses with actual
House/Water service routes. Pump supply uses the verified intake, assigned
workers, operation and fire state; check that only supplied sections become
wet after the scheduled update. Shift-V displays water status;
select the Pump or a field for concrete blockers. Pause the Pump, cut a Ditch
with Shift-X, restore the connection and exercise F5/F9. A restored or newly
eligible Pump must respect its scheduled supply boundary. Irrigation must never
unlock Rice/Cabbage/Soy or alter the existing Wheat/Millet and material-plantation
harvest adapters. Yield bonuses remain **PARTIAL / inactive**. Repeat historical
Rule24/25 production/save and earlier schema regressions independently.

### AGRI-04 validated scope, 2026-11-15

| Check | Result |
|---|---|
| Complete Release build and CTest |343/343 passed with configured Original inputs, zero skips |
| Focused Debug |14 distinct tests passed, with final irrigation and version-boundary reruns |
| ASan/UBSan |14 distinct tests passed, with final irrigation and version-boundary reruns; macOS LeakSanitizer disabled |
| Pure irrigation helpers |822 geometry, terrain, crossing and field-range checks |
| Historical schemas1–39 |123 complete SaveDocuments,25 DTO controls and four indexes compared byte-for-byte with protected references, totaling3,184,025 compared bytes |
| Historical schemas40–41 |15 complete SaveDocument pairs compared with frozen main8cee0fe, totaling3,030,744 document bytes; independent creator/restore processes cover growth, actual picked cargo, pause, returns, Wheat/Millet harvest and physical Food delivery |
| Independent core parity |74/74 cases passed; all existing non-fingerprint public fields and classifications remained literal-equal |
| Scripted SDL and Original sprites |Synthetic and real-asset runs passed through normal G/preflight/Loading/Playing startup, paid construction, water distribution, inspectors, overlay, removal and F5/F9; final2× captures opened |
| Original input protection |EXE, model, FarmConfig and both General asset files retained exact SHA-256, size, mode and modification time |
| Native human acceptance |Pending |

The first full run exposed five latest-version assertions that still reserved26
as unknown. Their revised controls admit the explicit26 lineage, keep historical
expectations and reject27. The final complete Release run passed after those
test-boundary updates. Pump presentation uses static verified poses. Immediate
eligibility/cut invalidation is the documented authored World adapter; numerical
crop irrigation effects and Original flood lifecycle remain PARTIAL/inactive.
