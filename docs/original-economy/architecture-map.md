# Original economy: architecture and contracts

The optional **City-v16 Rule10 / schema26 / policy3 / development revision27**
has paid production, transport, House evolution, taxes and recovery. Full original
parity remains partial; see [the play guide](player-handoff.md) and [Known Issues](../../KNOWN_ISSUES.md).

**Playable Agriculture** is the explicit macOS successor Rule27/policy3/schema43,
marker `authored-playable-agriculture-v1`, revision1. It inherits Rule26 and
activates all five existing Food fields through the shared AUTHORED80-tick
adapter, with actual typed Farm→Market→House cargo, quality and consumption.
Up to five one-field Farms fit the unchanged82-body/58-channel budget. Rice
retains source fertility100; no Pump requirement or extra water yield is added.
Historical Rules1–26/schemas1–42 and defaults remain exact. Original raw Harvest
and Windows/x87 research do not gate this separate gameplay contract. See
[Playable Agriculture](agriculture.md#playable-agriculture-agri-mac01).
References below to formerly unused27/43 are historical research status;
that pair is now allocated exclusively to this AUTHORED mode.

**Playable Fishing** is the explicit Rule28/policy3/schema44 successor,
`authored-playable-fishing-v1`, revision1, selected by regular F or
`--playable-fishing`. One new six-kind typed Food authority includes Fish2 and
reuses the existing FoodBatch/cart/Market/House operations. World owns paid
five-cell oriented Quays, finite ecology, typed real boats, shared water routes,
actual catches, dock returns/unloads and household consumption. Timing, portions,
regeneration and water policy are AUTHORED; source models and geometry remain
separate evidence. Rule27/schema43 and older generations stay exact without
migration. See [Playable Fishing](agriculture.md#playable-fishing-agri-mac02).

**Playable Hunting** is the explicit Rule29/policy3/schema45 successor,
`authored-playable-hunting-v1`, revision1, regular Y and `--playable-hunting`.
One seven-kind typed Food authority adds Meat4; its predecessors' five- and
six-kind DTOs remain exact. World owns paid2×2 Tent33, real Hunter40, finite
living prey75–77, exclusive targets, shared land routing, actual kills/cargo/
return/unload and both physical household delivery legs. Ecology, clocks,
portions and Meat quality85 are AUTHORED; original identities/model fields are
separate evidence. The unchanged82/58 budgets include reserved ecology slots.
No migration or cross-generation overwrite is admitted. See
[Playable Hunting](agriculture.md#playable-hunting-agri-mac03).

The [Agriculture architecture](agriculture.md) defines the explicit Rule24/
policy3/schema40 construction/Food foundations added during AGRI-02. Its separate
five-kind state and source-bound fertility preserve Rule1–23/schema1–39.
**Rule24 Food production is locked:** complete Original tending/harvest timing is unproved;
no authored calendar substitute or Food origin is active in that generation. Functional AGRI-02
chains and irrigation/ecology integration remain incomplete. Current Agriculture
new games explicitly select Rule25/policy3/schema41 for the three material
plantations. World owns paid multi-plant readiness and real Grower pickup/return;
only return credits the existing Tea/Lacquer/RawSilk ledgers. Growth80, unit yield,
land routing and regrowth remain expressly authored. Rule25 also retains the
expressly authorized authored80-tick Wheat/Millet Food adapter, with real
Market/House arrivals and consumption; Rice/Cabbage/Soy stay locked. No Original
seasonal clock is activated.
The separate Rule26/policy3/schema42 successor adds paid World-owned Ditch202
networks and oriented shoreline Pump203 bodies. Actual operation/staff/fire
eligibility and the observed phase27 control water distribution. Shared map
permissions, production bodies, workforce and route revision remain authoritative;
wet/supplier caches are derived. Field queries expose nearby supplied water,
while crop-specific yield effects remain PARTIAL and inactive. See the
[irrigation matrix](agriculture.md#irrigation-infrastructure-and-completion-matrix-agri-04).
AGRI-05 adds bounded `HarvestRules`/`FishingRules` and model-inspector
observations. They expose source-proved raw counters, quotas, receipts, prey
selectors and complete Quay geometry. Producer lifetimes, map navigation inputs,
unit conversion and the full FoodShop quality/transport contract remain
activation gates for Original reproduction. The AUTHORED fishing successor
above is a separate Rule28/schema44 World contract. See the
[hunting/fishing component matrix](agriculture.md#hunting-and-fishing-component-matrix-agri-05).
AGRI-06 exposes the existing sole World clock through a disposable Agriculture
calendar and paid-plant observations. Reference slot queries for all nine plants
reuse `CropRules` through `SeasonRules`. The next phase20 and phase27 opportunities
are derived from completed ticks, with no additional saved clock or event grant.
Current operation, workers, road access, actual authored progress, readiness,
Grower trips and water supply remain World observations. Original seasonal
production, runtime fertility/yield inputs and harvest-unit binding remain
incomplete. Rules1–26 and schemas1–42 retain their saved identities and behavior.
AGRI-02C adds resolved-input Grower dispatch, crop-qualified base-yield and raw
Farm-bin/Cart receipt operations to the existing
`openemperor-original-crop-rules` target. The reference Food quota initializer
contains five harvest and two tending slots; it does not establish one extra
World Farm channel, a complete live-worker census or immutable runtime settings.
The source byte throttle compares its old value before resetting a due attempt.
Raw bin credits expose clamped overflow, and actual Cart acceptance leaves its
residual cargo distinct from the accepted amount. These components create no
World actor, inventory, field work, food, UI action or saved state.
Runtime yield/rounding inputs, full Grower assignment/interruption/return
lifecycles and raw-to-House Food/quality conversion remain activation gates.
Rice/Cabbage/BeanCurd production is still **PARTIAL**. The paid mixed-city
calendar test's 19,584 elapsed ticks exercise positive Wheat/Millet and material
returns while all three locked Food columns remain zero. Rule27/schema43 remain
available proposal numbers, with no new generation selected or saved by this
work. Any authored replacement requires its own concrete approval and versioned
contract. See the [AGRI-02C matrix](agriculture.md) and the
[source contract](../reverse/original-agriculture-source-contract.md).
Further Original reconstruction adds pure `CropLifecycleRules` for the actual
Food-field end-slot mark and completed-slot expiration, plus `FoodRules` for
normal raw House consumption, Mill recipe-grade availability/selection and
ingredient request arithmetic. Requests, partial results and native return
values remain distinct from produced Food. The inspected Mill53→Actor25→
FoodShop66/Market→House graph has unresolved allocation, movement and receipt
boundaries. A separate read-only map-header query exposes the serialized region
operand and its signed low-word table selector; it does not extend World terrain
or save authority. Startup53-bit precision and persisted Farm-bin capacity are
now observed, while actual harvest rounding and later runtime writers remain
open. The selected direction is continued Original reconstruction; the authored
successor is inactive. See the [component boundary](agriculture.md#further-original-reconstruction).
AGRI-02D further qualifies initial candidate/queue/spawn arithmetic, resolved
ordinary Actor26 callbacks and cleanup, complete field callback mutations and
portable exact harvest arithmetic with explicitly supplied PC/RC. One actor
WORD7c carries the accumulated raw amount; it is not two pending/cargo ledgers.
Actual live operands, movement/interruption and temporal crop-identity/conservation
proofs remain open. No new Original Food Grower generation or save contract exists. The
[AGRI-02D matrix](agriculture.md#original-food-grower-reconstruction-agri-02d)
defines concrete AGRI-02E prerequisites; Rule26/schema42 stays exact.
AGRI-02E qualifies the actual mode17 distance/route/20-phase graph,
linked State5 and carrier-owned suspension13c, actual field unregister and
numeric slot reuse, and further live yield load/update owners. None provides
complete World routing/context/temporal resource admission. The new paid
five-field World/save test is explicitly a negative historical admission
control, not a positive Grower cycle. Rule27/schema43 remain unused; no raw
Farm origin, new active Grower save or second Food authority is added. See the
[physical integration matrix](agriculture.md#physical-food-grower-integration-and-completion-matrix-agri-02e).
AGRI-02E2 adds a bounded motion-only World session using that same navigator:
qualified flat predicates, cardinal flood/eight-direction ties, native20-phase
cell commits and computed8/9/10, with unsupported contexts kept distinct.
The one-microstep-per-World-tick binding is AUTHORED and does not activate native
Actor26 speed, creation, crop work or inventory. Existing5-tick couriers and
plantations remain exact. Session publication guards and terminal cleanup leave
historical saves unchanged; Rule27/schema43 remain unused. See the
[bounded navigation matrix](agriculture.md#bounded-world-grower-navigation-agri-02e2).
AGRI-02E3 binds that motion to actual autonomous, typed Actor26 lifetimes in a
separately enabled transient World session. Phase31 source attempts use actual
pre-tick paid workforce and a sealed source-entry/unique-perimeter-road witness.
The sole initial candidate needs no invented runtime-fertility score. Actual
arrival begins51 work callbacks; tending changes only World-owned transient
work/assignment state, followed by a real empty return and identity cleanup.
Native source counters remain distinct from the one-live-actor context fence.
Controller-only states also block historical save publication. There is no
harvest/cargo/Food origin, new saved generation or automatic activation. See the
[autonomous tending matrix](agriculture.md#autonomous-tending-acceptance-agri-02e3).
AGRI-02E4 adds `AutonomousFieldCycleV1` to the same transient controller:
one field/crop, actual tending, phase20 quantity/mark, calendar decay/expiration
and autonomous physical harvest movement with wait25. Incoming normal FP
context and the remaining live yield operands are not admitted. The entire
harvest callback is therefore blocked; explicit empty cancellation creates no
raw cargo, Farm receipt or historical stock. There is no Rule27/schema43 or
active-worker save authority. See the
[first-harvest boundary](agriculture.md#first-physical-harvest-boundary-agri-02e4).
AGRI-02E5 gives that exact Wait25 boundary a shared, immutable World admission
result. Actual identities, source Header+8 region and effective dry120 cells
are checked before precise FP/numeric-epoch refusals. The sealed result admits
no numeric profile. Its actual actor audit preserves the reason after cleanup.
The ordinary native integer prefix preserves incoming FP state; RC and other
live owners remain unbound. The initial Properties preservation and later
Play reload/date seed prevent a file-year shortcut. See the
[live-context matrix](agriculture.md#live-harvest-context-admission-agri-02e5).
Model29 is a submenu marker, with no Fruit commodity. See the
[completion matrix and boundaries](agriculture.md#material-plantations-and-completion-matrix-agri-03).

**Multi-field Agriculture** is explicit Rule30/policy3/schema46,
`authored-multi-field-agriculture-v1`, revision1. It inherits Rule29's sole
seven-kind Food engine and allocates one shared Farm work unit/tick fairly
across up to eight paid fields. Independent work/cursors are separate from Food
inventory, existing harvest origins and physical cart/House authority. Historical
Rules1–29 remain exact. See [the contract](agriculture.md#multi-field-agriculture-agri-mac05).

**Physical Food Growers** is explicit Rule31/policy3/schema47,
`authored-physical-food-growers-v1`, revision1. It inherits Rule30's paid fields,
seven-kind Food and bounded labor. Each Farm reserves a second movement channel
for one physical Grower, sharing its existing staffing. Only actual tending after
field arrival and the authored wait earns work; harvest creates one carried crop. Only actual
Farm return credits Food. Lifetime, field work, carried harvest and Farm receipts
are distinct authorities, with derived return reservations and shared navigation.
Historical Rules1–30 stay exact. See
[the contract](agriculture.md#physical-food-growers-agri-mac06).

**Seasonal Agriculture** is explicit Rule32/policy3/schema48,
`authored-seasonal-agriculture-v1`, revision1. It inherits Rule31's physical
Food workers and uses the sole completed World tick for nine crop windows.
Per-field readiness, wasted work, actual harvest work and expiry retain distinct
non-inventory histories. The second Hemp source channel uses the shared
navigator; only physical return credits the existing Goods account. No second
calendar or Food/Goods ledger is introduced. Historical Rules1–31 stay exact.
See [the contract](agriculture.md#seasonal-agriculture-agri-mac07).

**Food processing** is separately explicit Rule34/policy3/schema50,
`authored-food-processing-v1`, revision1, Q/`--food-processing`.
`WorldFoodProcessing` owns paid Mill53 jobs and FoodShop66 parent bindings.
The shared Food engine owns the sole12-column account: seven raw kinds and
grade-tagged lots of Dinners28. Real input arrivals, one-time debits, staffed
work/completion and physical shop/House arrivals precede the sole Food sink.
No Warehouse Food, Salt/Spices, parallel inventory or second demand is added.
Historical modes remain exact. See [the processing contract](agriculture.md#food-processing-agri-mac09).

**Advanced Food logistics** is explicit Rule41/policy3/schema57,
`authored-advanced-food-logistics-v1`, revision1. The same twelve-column Food
engine and existing channels own Warehouse relays/direct House delivery and
Shop→parent Market→House meals. `AdvancedFoodLogisticsState` stores only bounded
player routing and causal receipt/dispatch epochs; there is no parallel stock or
navigation engine. Salt/Spices and all earlier versions remain exact. See
[the authored logistics contract](agriculture.md#advanced-food-logistics-agri-mac17).

**Food Warehouses** is separately explicit Rule35/policy3/schema51,
`authored-food-warehouses-v1`, revision1, V/`--food-warehouses`. It inherits34.
The same twelve-column Food account owns Warehouse stock and transfers;
`WorldFoodWarehouses` validates immutable first inputs and accepted outward
receipts, with Market first inputs closing the raw House chain. Warehouse
construction and Goods/Aux remain unchanged. One additional counted Food
courier per Warehouse uses the shared navigator; derived UI/status caches add
no saved inventory. Rules1–34/defaults remain exact. See
[the Warehouse contract](agriculture.md#food-warehouses-agri-mac10).

**Agriculture reconfiguration** is separately explicit Rule36/policy3/schema52,
`authored-agriculture-reconfiguration-v1`, revision1, R/`--agriculture-reconfiguration`.
`WorldAgricultureReconfiguration` extends the shared command/status/restore path;
it retires only settled Food Fields, material plants and Pumps. Existing typed
work, receipts, Farm/source cursors and origin accounts stay authoritative.
A bounded eight-entry journal retains pending/closed paid IDs and immutable
request-time work observations, never inventory. Closed leaves publish no cells,
new work, water or worker commitment. Publication validates their source admission
and paid footprint lifetimes separately from today's occupancy. Runtime dispatch,
water invalidation, field work, physical returns, fire and finance reuse their
existing owners. Rules1–35/defaults remain exact. See [the matrix](agriculture.md#safe-agriculture-reconfiguration-agri-mac11).

**Irrigated harvest** is separately explicit Rule37/policy3/schema53,
`authored-irrigated-harvest-v1`, revision1, J/`--irrigated-harvest`. It inherits
Rule36 and changes Food harvest-history admission in `WorldOriginalFood`.
Existing per-field base work, earned irrigation bonus and seasonal waste must
account for every harvested80-unit cycle and its pending growth. Elapsed time
or a potential25% allowance cannot supply missing work. A fully wet cycle can
earn64 actual growth-work ticks plus16 bonus units; five subsequent physical
harvest-work ticks and actual Farm return still govern cargo and stock.

Rule37 also makes the existing neutral Well command in `WorldOriginalInfluence`
respect shared live-actor and paid-overlay claims across its complete footprint.
Actual current cells and begun edges block construction, including living
wildlife, Hunters and active couriers; an actor's future route is not reserved.
This prevents an accepted Well from invalidating an already present Hunter.

There is no new World state, inventory, clock or saved counter. Five Farms,
eight active Fields per Farm,32 lifetime Fields,32 plantation plants, the
eight-entry reconfiguration journal and82-body/58-channel budgets remain
unchanged. `World::create_irrigated_harvest` and
`World::restore_irrigated_harvest` use the existing policy/model/terrain inputs;
`persistence::restore_irrigated_harvest` shares the existing Food-processing
model and Hunting-terrain preparation. Schema53 adds only its exact rules
marker/revision to the inherited payload and requires its own write target.
Rules1–36/schemas1–52 and defaults retain their exact contracts without
migration; the historical harvest and neutral Well validators are not reinterpreted. See the
[contract and concrete defect](agriculture.md#irrigated-harvest-admission-agri-mac14).
Rule37 final-source full-suite, complete-city, native-input and human acceptance
remain pending; historical Rule36 evidence does not validate this successor.

**Quality-aware Food dispatch** is separately explicit Rule38/policy3/schema54,
`authored-quality-aware-food-dispatch-v1`, revision1, regular **8** /
`--quality-aware-food-dispatch`. It inherits Rule37's earned-harvest admission
and neutral Well footprint safety, together with the existing Rule36 economy.
Only physical raw Market-to-occupied-House load choice changes in
`WorldOriginalFood`. At dispatch, the actual occupied recipient's current
source-model House row supplies its FoodQuality requirement. A historical mixed
load already meeting that requirement is retained exactly. Otherwise the bounded
chooser uses existing raw scores and stock to select a qualifying subset of at
most four physical portions; if none qualifies, the dispatcher can try another
eligible target. Existing routes, target ordering, physical debits, reservations,
arrival and House consumption remain authoritative. No new blend, quality grant,
inventory, cost, workforce, capacity, limit or clock is introduced. A higher
requirement earned during travel is not predicted or guaranteed at arrival.

`World::create_quality_aware_food_dispatch` and
`World::restore_quality_aware_food_dispatch` use the same immutable permissions,
prepared Food-processing model and terrain inputs as37;
`persistence::restore_quality_aware_food_dispatch` selects exact schema54 before
the inherited generations. Schema54 requires the new marker/revision and every
inherited identity, without a new saved state or dispatch-need epoch. Restore
validates physical cargo/accounting without treating a later House requirement
as proof that an earlier valid dispatch was impossible. Only an existing valid
schema54 target can be overwritten by its writer; schemas1–53, Rules1–37,
J37/`--irrigated-harvest`, R36 and defaults remain exact without migration.
Rule18 remains recommended play. Rule38 native acceptance, the full451-case
Debug/Release/ASan+UBSan matrix and actual whole-city acceptance are **PENDING**;
human acceptance is **NOT_RUN**. No Original dispatch or runtime parity is claimed.

**Irrigation productivity** is separately explicit Rule33/policy3/schema49,
`authored-irrigation-productivity-v1`, revision1. `WorldIrrigationProductivity`
records per-crop wet work, earned/clipped bonus and derived quarter carry;
`WorldIrrigation` remains the only water topology/supplier owner. Existing
base-work counters keep actual labor ticks, and the seasonal progress queries
add earned bonus units. Food Growers, Hemp and plantation paths retain the sole
physical pickup/return authority; no inventory, clock or navigator is added.
Historical Rules1–32 stay exact. See
[the contract](agriculture.md#irrigation-productivity-agri-mac08).

## Versions and source preparation

| Generation | Saved contract and scope |
|---|---|
| Rule7 / schema23 | Frozen original House state, immutable model binding and scheduler; no active economy. |
| Rule8 / schema24 | Frozen paid Well72 desirability sources; no water, population or production. |
| Rule9 / schema25 | Frozen neutral six-goods ledger; real World goods remain unsupported/zero. |
| Rule10 / schema26 / revision27 | Current explicit paid economy; incompatible development revisions are refused. |
| Rule11 / schema27 / revision27 | Separate explicit paid economy with authored FireWatch and actual Inspector visits; bounded fire/tax provenance. |
| Rule12 / schema28 / revision27 | Separate explicit sustainable-economy contract: three paid Food Farm/Field chains and installed-worker upkeep every 816 placement-relative ticks; retains paid Rule11 fire protection. |
| Rule13 / schema29 / revision27 | Separate authored needs-aware Warehouse/Market goods selection; inherits Rule12's economy, fire protection and existing limits. |
| Rule14 / schema30 / revision27 | Separate cardinal-water House query; inherits Rule13 logistics and unchanged economy/bounds, with immutable source terrain. |
| Rule15 / schema31 / revision27 | Explicit authored Inspector-coordination experiment; inherits Rule14, skips other actual incoming Inspector commitments and unexpired real protection for new dispatches. Elite17 retention remains unproved. |
| Rule16 / schema32 / revision27 | Separate authored deadline-aware Inspector dispatch; inherits the cardinal-water/market/economy contracts, ranks physical deadlines without building-class preference and coalesces usable incoming trips. Retention assessment is separate. |
| Rule17 / schema33 / revision27 | Separate authored deadline-aware service selection; inherits Rule16's fire policy and all economy/bounds, ranks actual expiry and physical travel, coalesces real same-role visits and retains a complete canonical House cursor. |
| Rule18 / schema34 / revision27 | Separate authored deadline-aware Market-to-House Food selection; inherits Rule17's services, fire and economy. Physical stock, real incoming cargo and prepared route timing determine urgency; production, Farm-to-Market selection and all bounds remain unchanged. |
| Rule19 / schema35 / revision27 | Explicit authored safe demolition of never-occupied Common2x2 Houses and paused, physically settled Clay Sources. Inherits Rule18; bounded retirement provenance retains paid identities, extraction, latest completed Clay trip and closed installed upkeep. No refund, migration or budget increase. |
| Rule22 / schema38 / revision27 | Explicit paid Music211→Performer34→Theatre75 slice. Inherits Rule18 and replaces only Music's direct House-service adapter. Actual one-way arrival owns a separate venue32 timer; no House96, Actor36 or Rule19 retirement authority. Automated World/save/scripted SDL coverage; native/human NOT_RUN. |
| Rule23 / schema39 / revision27 | Explicit paid School→Performer→Theatre→VenueWalker→occupied House Music. Inherits Rule22 and the unchanged Rule18 economy. Real current-Music arrival alone assigns the existing House96 timer; cached targeted roundtrip, phase35 clock, typed lifetime IDs and strict JSON are authored. Rules1–22/schemas1–38 stay separate; Original roaming/clock/save parity and native human acceptance remain open. |
| Rule24 / schema40 / Agriculture revision28 | Frozen paid source-bound five-kind Food foundations and Rice fertility100 admission. Food growth/harvest/quality remain locked; existing historical plant adapters and exact saves stay unchanged. |
| Rule25 / schema41 / plantation revision1 | Current explicit Agriculture material plantations:32 paid matching plants, six sources within82 bodies/58 channels; authored80-tick finite readiness, actual Grower pickup/return and regrowth. Existing six Goods/five Aux ledgers remain sole authority. The expressly retained authored Wheat/Millet80-tick adapter uses the sole five-kind Food ledger and physical House deliveries/consumption; Rice/Cabbage/Soy stay locked. Exact marker/catalog, create/restore and Recovery; no migration or default change. Validation results are separately reported. |
| Rule26 / schema42 / irrigation revision1 | Explicit Agriculture irrigation successor inheriting Rule25. Paid terrain ditches and four-orientation2x2 shoreline Pumps, phase27 cardinal water distribution, derived wet/supplier cache, field water queries and strict source-bound persistence. Existing harvest adapters continue unchanged; numeric irrigation yields remain inactive. Separate `--original-irrigation` selection and exact marker, without migration. |
| Rule27 / schema43 / playable revision1 | Explicit Playable Agriculture; inherits Rule26, shared80-tick authored production for all five existing crops, five paid one-field Farms, actual typed delivery/quality/consumption and exact Save/Recovery. Original raw-yield research remains separate; no migration, historical overwrite, Windows dependency or default change. |
| Rule28 / schema44 / fishing revision1 | Explicit authored Fishing; sole six-kind Food, paid Quays, physical boats/unloads and unchanged historical Agriculture. |
| Rule29 / schema45 / hunting revision1 | Explicit authored Hunting; sole seven-kind Food, finite prey, paid Tents/Hunters and physical Meat return/unload. |
| Rule30 / schema46 / multi-field revision1 | Explicit authored multi-field Agriculture; inherits Rule29, up to eight paid fields/Farm sharing one work unit/tick, separate lifetime work/cursors and the unchanged sole Food ledger, capacities and82/58 budgets. Exact markers, release-time quotas, Save/Recovery and no migration or cross-generation overwrite. |
| Rule31 / schema47 / physical Growers revision1 | Explicit authored physical Food Growers; inherits Rule30, one staffed worker/Farm and one-crop return cargo through the shared navigator. Only actual source return credits the sole Food ledger. Exact lifetime/work/route/receipt/reservation validation, Save/Recovery and no migration or cross-generation overwrite; historical Rules1–30 remain exact. |
| Rule32 / schema48 / seasons revision1 | Explicit authored seasonal Agriculture; derives nine growing windows from the sole World tick,80-work readiness, actual Food harvest work and one end-slot expiry grace. Real Food/Hemp/plant pickup and return retain sole inventory authority. Strict ready-cycle provenance, work/waste/cargo/receipt validation and no historical migration or overwrite. |
| Rule33 / schema49 / irrigation productivity revision1 | Explicit authored water-driven growth; inherits Rule32 and retains actual base-work ticks, per-crop wet/bonus/clipped history and fractional carry. Existing phase27 paid supply alone permits +25% bounded growth work; actual harvest/pickup/return remains sole inventory authority. All older saves/defaults stay exact. |
| Rule34 / schema50 / Food processing revision1 | Explicit paid Mill53/FoodShop66 successor to33. One12-column Food authority preserves seven raw ingredients and graded Dinners28, finite physical transport/reservations, one-time recipe inputs, staffed work, actual output and sole House consumption. Exact first meal provenance and strict source-bound restore; no defaults or historical migrations. |
| Rule35 / schema51 / Food Warehouses revision1 | Explicit successor to34. Paid Warehouses join the same twelve-column Food account with bounded storage, physical source debits, another real forwarding leg and immutable first receipts. Existing construction/Goods/Aux, historical generations, defaults and82/58 limits remain exact. |
| Rule36 / schema52 / Agriculture reconfiguration revision1 | Explicit successor to35. Settled paid Food Fields, material plants and Pumps close without refund or erased work/cargo/history. Persistent Drain and request-time observations bind actual work and returns; exact source/footprint lifetimes, closed Pump clocks/upkeep and unchanged lifetime82/58/32 limits precede publication. Source/stock owners stay refused; historical saves/defaults do not migrate. |
| Rule37 / schema53 / irrigated harvest revision1 | Explicit successor to36, marker `authored-irrigated-harvest-v1`. Food harvest admission uses retained actual base work plus earned wet bonus minus seasonal waste. Neutral Wells honor shared live-actor/begun-edge and paid-overlay footprint claims. Five real harvest-work ticks, physical cargo/return, all inherited ledgers and bounds remain authoritative. No new saved counter/state, automatic migration or historical overwrite; exact marker/revision and source-bound restore precede publication. Acceptance evidence is separate. |
| Rule38 / schema54 / quality-aware Food dispatch revision1 | Explicit successor to37, marker `authored-quality-aware-food-dispatch-v1`. Only raw Market-to-occupied-House load selection uses the actual current source-row FoodQuality requirement at dispatch. Preserve qualifying historical mixed loads; otherwise select a qualifying physical subset within cart4 or another eligible target. No new blend, stock, arrival/quality grant, saved need epoch, cost, staffing, storage, clock or82/58 limit. Exact54 marker/revision and inherited identities; no historical migration/overwrite. Native/full451/whole-city acceptance PENDING; human NOT_RUN. |
| Rule39 / schema55 / complete Agriculture reconfiguration revision1 | Explicit successor to38, marker `authored-complete-agriculture-reconfiguration-v1`. Empty/settled Farms, three plantation sheds, Quays, Tents, Mills, FoodShops and Food Warehouses may close through the shared Drain/Demolish command path. Retain all paid identities, typed accounts, physical returns, recipes/receipts, idle channels, closed fire/upkeep history and the eight-row journal/82-body/58-channel lifetime budgets. Nonempty or active contexts finish existing physical work/delivery or refuse precisely; no discard, refund, migration or historical overwrite. [Contract](agriculture.md#complete-agriculture-reconfiguration-agri-mac15); validation is reported separately. |

The separate [OE53 source-cell terrain experiment](../rendering/oe53-terrain-integration.md)
uses Rule20/schema36 and inherits **classic Rule6**, with no Original economy
state or revision27 inheritance. It retains unchanged policy3, old RampLinks
and BridgeSpans, while native raw ramp admission remains refused.

The separate [OE54 land-trade experiment](oe54-trade.md) is Rule21/schema37
and likewise inherits classic Rule6. Existing native Pottery/Warehouse/Courier
inventories remain sole authority; finite external offers and paid orders have
their own source/model/difficulty-bound journal. No Original goods, finance,
merchant, partner or gateway contract is expanded.

The [production candidate register](oe55-production.md) grants no gameplay
authority by inspection. Raw model rows do not extend prepared capabilities,
World object kinds, inventories or saves. The separately implemented Rule24/25
contracts above own their admitted behavior; unsupported register rows stay
closed. Rule18 and classic Rule21 retain their own authority and saves.

Rules1–25 and schemas1–41 retain their identities and canonical bytes. City-v11
Rule3 and City-v16 Rule4 defaults are unchanged; no automatic migration opts older
saves into Original economy. Bridge/Ramp infrastructure retains its existing contracts.

Rule25 extends the one Agriculture lineage and inherits Rule24's Rule18-based
terrain, finance, market, service and fire contracts without venues, demolition
or trade. `PlantationsState` saves plant work, picked cargo, actual receipts and
typed worker lifetimes; `World` reuses the existing navigator and movement
channels. Rendering supplies no work or stock. The marker is
`authored-agriculture-plantations-v1`, with catalog
`tea26-237-lacquer27-238-mulberry28-239-v1`; source/model/terrain and inherited
Agriculture identities are independently rechecked on restore. Food remains
closed in24;25 admits one productive Wheat/Millet field per Farm with authored80
productive ticks per portion, existing capacities/cart4/scores20/80 and actual
House receipts/consumption. The remaining three Food columns stay closed.
Automated luxury-consumer controls use explicitly authored lower-House needs;
the Food-positive variant requires real Food/Water/Ancestor input. Neither
establishes native-model city progression.
Rule11 inherits the unchanged Rule10 economic values and uses its own fire guard;
Rule10 still rejects FireWatch. The [fire protection contract](oe36-fire-protection.md)
defines its authored building, actual arrivals and separate schema27 validation.
Rule12 has a separate create/restore and menu/CLI choice. It preserves original
model values, taxes, harvest periods, needs, immigration, goods, services and fire
mechanics. Only its authored Food count and upkeep interval differ; see the
[sustainable-economy contract](oe37-sustainable-economy.md). No save is migrated.

Rule13 has its own exact create/restore, **M Needs-aware logistics** menu entry
and `--original-market-logistics` CLI option. Its selection policy is authored,
not recovered Emperor behavior. Original model values, prices, production,
consumption, taxes, 816-tick installed upkeep, three Food chains, fire protection,
body/courier bounds and physical transport remain inherited from Rule12.
The [market diagnosis](oe39-market-diagnosis.md) records the Rule12 cause;
the separate [retention assessment](oe39-market-retention.md) evaluates Rule13
without treating a new selector as proof of sustained supply or fire safety.

Rule14 has its own exact create/restore, **W Cardinal-water economy** menu entry
and `--original-cardinal-water` option. The evidenced query adds10 once when
raw original Terrain bit4 occurs directly outside a paid House's cardinal edge.
Diagonal/interior water does not count. Common bodies use2×2; an empty Elite
plot gets no bonus and the authored materialization transaction authorizes4×4.
The immutable source-hash-bound masks are prepared eagerly, never serialized or
read in frames/ticks. Restore independently reconstructs them from the original
map. Cell DES remains−100…100; only this recipient query may reach110. The
[OE40 investigation](oe40-desirability-investigation.md) separates original
query evidence and restricted adapter lifetime from actual paid Xia/Normal16→17
at tick7333 (raw70+10, current/next needs met). Its following 20,400 ticks lose
supply/type/fire retention and have −3241 operating cashflow; stable Elite17
retention and financing remain unproved. Historical Rule12/13's source-only
DES79 bound is unchanged; no old save or model is migrated.
The measured site's bit4 neighbors also carry stored`0x80000` and lie outside
the shared Diamond. Its legal body and paid result establish the immutable raw
snapshot adapter, not a visible shoreline or original post-load/runtime parity;
the evidenced helper has no off-map filter and the predicate remains unchanged.

Rule15 has separate create/restore APIs, **I Inspector coordination** and
`--original-inspector-coordination`. Its exact schema31 marker is
`authored-inspector-coordination-v1`; the inherited market/cardinal markers and
live source-bound terrain remain mandatory. The bounded selector examines
existing saved physical trips, grants no coverage before actual arrival and
adds no saved cache. Paused/burning sources do not cancel a moving Inspector;
waiting actors do not reserve targets. A road repair can legitimately resume a
trip after a replacement was dispatched, so restore does not forbid all duplicate
destinations. All fire numbers, prices, needs and installed upkeep remain exact.
The [OE44 comparison](oe44-elite17-stability.md) documents the measured duplicate
work and failed retention windows; this opt-in is not a stable-Elite17 promise.

Rule16 has separate `create_original_deadline_fire_dispatch` and
`restore_original_deadline_fire_dispatch` APIs, **D Deadline-aware fire dispatch**
and `--original-deadline-fire-dispatch`. Its exact schema32 marker is
`rules.deadline_fire_dispatch: "authored-deadline-fire-dispatch-v1"`.
The inherited market/cardinal markers, full source-map/model identities,
immutable live-rederived terrain and Policy3 remain mandatory. The exact Rule15
coordination predicate stays Rule15-only; Rule16 selects its own dispatcher.
There is no migration, new saved mutable authority or change to Rules1–15,
general defaults, original models, needs, costs, limits, production, consumption,
movement speed, fire-risk growth, incident duration, protection duration or
816-tick installed upkeep.

For an idle, operating, staffed Inspector, the selector reads existing bounded
cached routes and real saved outbound trips. It predicts arrival from physical
edge count and progress, and an ignition deadline from the unchanged
placement-relative risk kernel and actual protection expiry. A currently burning
target that can be reached before natural expiry contributes that expiry as its
response deadline; a later arrival competes to prevent the next incident.
There is one ordering for eligible Houses, Markets, Watches and other paid
buildings, with no unconditional burning-first tier or Elite preference.
The initial pivot ranks physically feasible arrivals before late ones;
feasible candidates use the smallest arrival slack, while late candidates use
the greatest lateness. Ties use earlier deadline, shorter physical round trip
and the existing canonical cursor. A matching moving Inspector coalesces a new
dispatch if its ETA meets the target deadline or is no later than the candidate's
arrival. Route-pending or waiting actors promise no arrival. Source pause/fire
does not cancel a trip already moving.

One bounded linear scan can replace a feasible pivot with an earlier-deadline
candidate `k` whose own outward arrival meets its deadline. It does so only
when visiting `k` and physically returning first still lets the pivot meet its
original arrival deadline, while the pivot's full
physical outward/return trip would make `k` miss its deadline. A response to an
existing fire must arrive strictly before natural expiry; an arrival at the
predicted ignition tick can prevent ignition because movement precedes fire.
The same canonical ranking breaks ties among qualifying alternatives. This is
one pivot and one alternate scan over existing cached routes, with no all-pairs
graph, saved visit plan, extra navigation or grant of two future visits. Only
the selected immediate trip dispatches; after its real return, ordinary World
dispatch evaluates the current state again. Predictions never grant protection
or reset risk: only actual arrivals invoke the unchanged fire kernel.

The fully paid `paid_return_blocking_exchange` regression in
`DeadlineInspectorWorldTests.cpp` follows both real arrivals and an exact
restored continuation, distinguishing the short-first Rule16 order from Rule15.
It is a bounded dispatch regression, not city retention evidence. Rules13–15
retain their own unchanged selection contracts.

The [OE45 assessment](oe45-fire-coverage.md) separately records a paid
near-Watch/grid city with20400 consecutive Elite17 ticks,400/400 current needs,
zero target fire/devolution/vacancy and+4951 operating cashflow. All twelve other
Houses remain inhabited with measured residual deficits; other buildings still
burn. The finite paid result does not establish indefinite stability or universal
fairness, and selecting the mode alone does not reproduce the plan.

Rule17 has separate `create_original_deadline_service_dispatch` and
`restore_original_deadline_service_dispatch` APIs, **T Deadline-aware services**
and `--original-deadline-service-dispatch`. Schema33 requires
`rules.deadline_service_dispatch: "authored-deadline-service-dispatch-v1"`, plus
the exact inherited fire, market and cardinal markers. The Rule16 predicate and
restore remain exact16; its unchanged fire selector is explicitly inherited17.
All nine service roles retain their existing actual visit eligibility, Paper
input, workforce, source operation/fire gates and prepared navigation.

The service candidate scan uses the complete canonical paid House list as its
cursor, then tests present occupancy, visit admission, fire and route legality.
A burning last destination remains a cursor anchor. Deadlines come from actual
last-arrival witnesses and the existing40/96 countdowns on phase35, independent
of whether inspection occurs before or after that tick's decay. A never-visited
House uses its actual first-admission tick. Physical outward ETA includes the
ordinary dispatch/movement boundary; actual incoming ETA uses remaining edges
and progress. Paused/burning sources do not cancel already begun visits.

Negative arrival slack precedes positive slack, with greatest lateness first;
future candidates use least arrival slack. Ties use earlier expiry, shorter real
round trip, then the canonical cursor. Another enabled, nonwaiting, outbound
same-role visitor coalesces a candidate only when its real ETA meets the expiry
or is no later than the candidate's. A faster late replacement may still compete.
Returning, waiting, pending or merely selected actors grant no service. The scan
uses existing bounded vectors/routes; no new World copy, scheduler, Navigator,
all-pairs graph, mutable queue or saved field is introduced. Real arrival alone
applies the unchanged timer. Food selection, Goods logistics, costs, installed
upkeep, construction limits and fire timing are separate unchanged contracts.
The [OE46 assessment](oe46-citywide-reliability.md) separates legal paid controls,
actual citywide events and finite gameplay acceptance from this authored rule.

Rule18 inherits those service and Inspector dispatchers explicitly, retaining
their exact historical predicates. Only Market-to-House Food selection changes:
the first physical depletion deadline precedes earlier actual arrival, complete
visit/return duration and the complete canonical cursor. The deadline uses actual
portions and the existing40/397 modulo816 consumption clock. Only real loaded,
outbound, nonpending Food cargo with usable remaining path/progress can extend
the bounded forecast; late incoming cannot erase an earlier empty interval.
Ordinary headroom reserves every actual load even when it cannot be predicted as
timely coverage. Explicit source pause returns cargo; source fire or staff loss
does not invalidate already begun movement. No forecast becomes saved authority,
and only actual arrival books stock/quality. Farm-to-Market selection and all
production, capacities, costs, timers, movement and consumption remain unchanged.
The [OE47 assessment](oe47-food-reliability.md) records the finite paid improvement
and the residual target/Farm-fire and resupply gap separately.

The [OE48 assessment](oe48-citywide-fire-reliability.md) changes no production
dispatcher, saved field, rule or schema. Its explicit QA player plan
`oe48-watch-phase1-third-food-three-markets` buys the second Watch and third
Food chain earlier, plus a third paid Market within existing limits. The real
5395→25795 window retains Elite17 with400/400 needs and no target fire, and all
thirteen occupied Houses complete5200/5200 current evaluations. Five House fires/
2915 burning ticks remain, including individual fire regressions. This meets
the finite intermediate goal, not full city stability or original parity.
Its naturally later entry also changes the observation calendar;27 pre-window
Food misses remain recorded. Rule19/schema35 was unallocated during that OE48
assessment; it is now the separate demolition contract above. The OE48 player
plan itself preserves Rules1–18/schemas1–34, defaults, prices, timers, limits
and physical authority.

`ModelData` reads the selected installation's `Model/EmperorBuildingModels.txt`
within its canonical root: regular file, at most 256 KiB, lines at most 4096 bytes,
unique Building IDs and complete 13-field Building/24-field House grammar.
`OriginalRulesModel` prepares all 15 House rows and admitted named providers for
one Difficulty. Building values use checked signed `base * modifier / 100`,
truncating toward zero; House values use checked `clamp(base + modifier,-99,100)`.
The [model register](model-provenance.md) binds labels, units and evidence.

Create/restore receives a `shared_ptr<const OriginalRulesModel>`. Worlds never
search for files. Saved source identity includes format, SHA256, byte count and
Difficulty; prepared rules/tables and runtime pointers are not serialized.
F5 checks the actual file identity before atomic replacement; F9 prepares and
validates a new candidate before publication. Missing or changed sources reject
I/O without changing the live city or prior save. Frames and ticks perform no
model reading, hashing, preparation, asset loading or navigation preparation.

## Clock and update order

World ticks are the only saved clock. Mapping version 1 assigns one scheduler
phase per existing 20 Hz tick; this speed and calendar integration are authored.
For completed ticks `t`, the next dispatch is:

```text
phase = t % 51
step  = (t / 51) % 16
month = (t / 816) % 12
year  = t / 9792
```

Phase 35 decrements service timers; phase 39 evaluates evolution, followed by
six-goods and Food consumption only at step 0 or 7. First consumption completes
at ticks 40 and 397. A real arrival earlier in that tick can supply the evaluation
and consumption; the old 400-tick demand path does not run as a second authority.
Taxes use the pre-tick occupied/non-burning state every 816 ticks, before upkeep,
production, actual movement, fire, immigration and House dispatch.

The original static evidence is narrower than this integration. On the pinned
EXE recorded by [the model contract](../reverse/original-model-contract.md),
`0x4ac2e4..0x4ac2f9` and `0x4ac4c8..0x4ac4e7` establish phases 0..50;
`0x4ac4e8` targets `0x4ac45e`/`0x4ac48f` for phases 35/39.
`0x519025..0x51905b` gates post-evolution consumption on selector0/7;
`0x4ac650..0x4ac67e`, `0x4ac6b8..0x4ac6c9`, `0x4ac794..0x4ac7b4` establish
16 passes and a 12-value outer counter. The original year increment at
`0x4ac7ce..0x4ac7e9` uses outer value1, unlike the elapsed-year counter above.
These read-only findings do not establish original real-time speed or all
scheduler work. No original executable is run by this implementation.

## Paid sources, inventories and actual arrivals

The active bounds are 82 bodies, 58 couriers and 20 Houses. All bodies, fields and
plants are purchased through normal commands. Population belongs solely to
`OriginalHouseState`; old `Building.population` remains zero. Authored immigration
starts no earlier than 120 ticks after purchase and then admits up to two people
every 40 ticks, bounded by prepared capacity and an actual safe road entrance.
Residents provide deterministically allocated workers, including Elite residents;
this is an explicit adapter rather than recovered original labor policy.

Six House goods are Hemp, Ceramics, Tea, Silk, Bronzeware and Lacquerware.
HouseState is their sole House inventory; the typed ledger owns non-House stock,
cargo, reservations and historical counters. Pottery becomes Ceramics exactly
once on successful Warehouse arrival; the old Warehouse Pottery slot stays zero.
For every good, checked conservation requires:

```text
produced + imported = consumed + demolished + stock + cargo
```

Reservations commit source stock and destination/return space; they add no mass.
Only actual loading creates cargo and actual arrival credits the destination.
Transfer handles bind CourierId to a monotonic sequence; stale or duplicate
arrivals fail. Pause/disconnect preserves cargo and begun-edge safety, using the
same navigator for return and paid road repair. Goods/target rotation is bounded;
finite visit tests do not prove universal starvation freedom.

Rule13 and its explicit Rule14/15/16 descendants replace Warehouse-to-Market/Paper and Market-to-House commodity
selection. It queries actual occupied, operating, non-burning Houses, their
current model needs, incoming reservations and physically reachable cached routes.
Missing current goods precede current-stock buffers and usable next-stage goods;
next-stage eligibility uses actual DES and non-goods requirements, without a
Common-to-Elite conversion. A half-full House buffer triggers refill; a missing
current need takes precedence even above that threshold. Bronze/Lacquer
alternatives include actual stock and incoming commitments. Within a tier,
normalized stock per need precedes the existing saved target/good cursor for
deterministic tie rotation. Warehouse selection accounts for a staffed Market's
reachable House demand, its pool and incoming cargo; the staffed Paper input
chain remains available. This adds no actor, stock, grant or saved demand cache.
House capacity remains eight per good, cargo four and road movement five ticks
per edge. Loading, reservation, cancellation, return and actual-arrival authority
remain unchanged; no finite comparison proves universal fairness.

Recipes and 80-productive-tick harvest periods are authored. Every required input
is debited atomically with output credit: Wood+internal Ore→Bronze;
Bronze+Clay→Bronzeware; Lacquer+Wood→Lacquerware; RawSilk→Silk; Hemp→Paper.
Plants are separately purchased and owned. Wood/Bronze/RawSilk/Lacquer/Paper are
five auxiliary materials, not extra House goods. Exact source evidence is in
[the luxury contract](../reverse/original-luxury-source-contract.md).

Food has separate Wheat/Millet quantities, cargo and arrival witnesses. Authored
crop scores 20/80 feed the original quality blend only on positive House delivery.
Rules10/11 admit two paid Food Farms with one uniquely owned adjacent Field
each; Rules12/13/14/15 admit three within the unchanged global body/courier bounds.
Stock depletion resets quality; an authored sink consumes one unit per occupied
House at 0/7 boundaries and records real misses. Six-goods consumption uses the
current model row independently per good: Bronze/Lacquer satisfy needs as OR,
but both stocks are consumed. See [goods evidence](../reverse/original-goods-consumption-food-contract.md).

AGRI-02B adds a separately linked pure `original::CropRules` component for the
five field identities, source slot queries and bounded work/quantity/wait,
base-yield and runtime-fertility operations. It owns no World or saved state.
The ordinary relative actor clock
is now source-observed. Complete field initialization, worker lifecycle and
yield/unit inputs still gate playable Rice/Cabbage/Soy production. See the
[PARTIAL completion matrix](agriculture.md#agri-02b-crop-completion-status).
AGRI-04 subsequently assigned Rule26/schema42 to the explicit irrigation
successor. AGRI-MAC01 subsequently allocates Rule27/schema43 to the explicit Playable Agriculture contract.

Nine services use paid 207/208/211/212/213/214/215/217/219 providers, real workers,
operation/fire/road gates and actual walker arrival. Medicine/culture grant only
their corresponding 96 timer; religions their own 40 timer. Availability or a
future trip grants nothing. Confucian 219 serves occupied Elite Houses and requires
real Paper delivery, consuming one Paper per new successful dispatch. Targeted
School→House visits and this Paper policy are authored; original Performer/Venue
chains remain incomplete. See [spawn](../reverse/original-service-spawn-contract.md),
[culture](../reverse/original-culture-source-contract.md) and
[religion](../reverse/original-religion-source-contract.md) evidence.

The separate [Rule22 music-venue contract](oe56-culture-venues.md) replaces only
Music211's House visitor with a typed monotone Performer ID per successful spawn.
The fixed paid courier is a bounded movement channel, not the performer's
identity; after its actual one-way arrival it has no live position or visible
actor. A paid 4×4 Theatre75 owns the sole Music32 timer and real arrival witness.
The authored phase35 clock handles attempts and duration; arrival precedes that
tick's countdown. At most two Music Schools and two venues fit inside the unchanged
82-body/58-channel bounds. There is no Music House grant, Actor36, new religion
effect or automatic migration. Old School→House and religious services remain
exact in their own generations. Schema38 requires its own marker and culture
authority plus all inherited Rule18 source/terrain/model/policy contracts.

The Music School remains an inherited physical model-DES source even though its
Rule22 lifecycle is stored in `culture.schools`. Runtime influence caches and
complete-save validation must see that same source. The Theatre is not added to
the influence mapper. This preserves School desirability without introducing a
House Music96 visit, free venue aura or a new Original75 source observation.

The separate [Rule23 venue House contract](oe57-venue-house-service.md) extends
that exact School/Performer/Venue slice with one paid Theatre-owned movement
channel per venue, within the existing58 combined channels. Each successful
spawn allocates a distinct typed monotone VenueWalkerId. No current Music means
no eligible source callback; the fourth eligible full-staff phase35 call may
choose one legal cached occupied-House route using the inherited service
selector. This targeted physical outward/return policy is authored; the
Original instead distributes near an actual roaming actor.

Only actual accepted House arrival queries CURRENT venue Music and assigns the
existing sole Music96 timer/witness. Current source operation/staff/fire are
additional authored arrival gates; expiry, refusal, dispatch, render and restore
grant nothing. Home arrival retires that lifetime without a visible idle actor.
Schema39's mandatory new marker, immutable first receipt and per-trip/per-House
Music provenance retain exact paid source/model/map/terrain identities, global
and per-source ID/sequence/clock/return bounds and shared workforce/fire history.
All embedded housing evaluations preserve actual visit provenance. No second
service simulator, route authority, House timer, Theatre DES source, extra
worker, limit increase or migration is introduced. Rule22 remains exactly38;
Rule18 remains recommended, while23 is selected through Advanced/Legacy or its
separate CLI flag. See the [Actor36 source investigation](oe57-actor36-investigation.md)
for evidence classifications and unresolved Original semantics.

## Houses, geometry, finance and presentation

Common types 2–10 remain 2×2 and terminal at 10; Elite 11–17 are a separate family.
The paid 80-Funds Elite plot starts empty 11/2×2. At its first actual admission,
all 16 future claims, equal signed height, original protection, infrastructure,
road entrance and begun actor edges must pass before atomic 4×4/11→13 publication.
A conflict leaves the plot empty for a later normal attempt. Identity, stock,
paths and history stay intact; later 13→12 devolution never shrinks the body.
No Common→Elite conversion is inferred. [Lifecycle evidence](../reverse/original-house-lifecycle-contract.md)
distinguishes original family geometry from this authored placement transaction.

Evolution uses actual DES, water, quality, goods and nine timers at phase 39.
Prepared DES sources are paid Well72 and admitted service bodies in BuildingId
order; build/restore or permitted source removal rebuilds the cache, never frames
or ticks. Original wall blocking and full source-manager lifecycle remain open.
[Source evidence](../reverse/original-desirability-source-admission.md) does not
grant construction permission by analogy. Production/House demolition is blocked;
only neutral Well72 influence sources have the existing no-refund removal path.

Tax is authored direct collection of pre-tick `occupants * prepared TaxRate`
every 816 ticks, without an invented TaxOffice. Upkeep is 2 Funds per installed
required worker every 400 placement-relative ticks in Rules10/11 and every 816
in Rules12/13/14/15, including pause, fire and unstaffing.
Cumulative per-type taxable units and actual arrival/transition witnesses constrain
restore; they are bounded proofs rather than full event journals. Existing Funds
and accounting counters are the sole monetary authority. Purchases need available
Funds; real upkeep may cause debt. Overflow is checked before tick mutation.
The authored live goal needs six occupied non-burning Houses, one current Common
PlainCottage 5+, 50 residents, actual positive tax and nonnegative Funds.
[Tax evidence](../reverse/original-house-tax-contract.md) does not establish full
original taxation or original campaign goals.

Original House art uses verified type/body-compatible sprites for types 3–17;
empty 2×2 Elite plots retain named fallbacks. Eager preparation validates source,
layout, anchors and alpha within existing budgets. Drawing/picking share prepared
resolution and actual signed-height body; no graphical field enters a save.
Other buildings/walkers retain fallbacks; [image evidence](../reverse/original-house-visuals.md)
is separate from native human acceptance.

## Save safety and developer checks

Schemas26–33 validate complete identities, map/mask/policy/model binding, paid origin,
geometry, route/progress, capacities, conservation, timing and finance before
publication. Unknown/duplicate/missing/mistyped fields, incompatible revisions,
unsupported authority and impossible histories fail atomically; 8 MiB document and
32-level nesting limits remain. Recovery requires explicit OriginalProduction
access: a protected start and up to five 1200-tick checkpoints; opening one forks
history while preserving the source. LegacyOnly remains the API default.

Schema29 requires exact Rule13 identity and
`rules.market_logistics: "authored-needs-aware-market-v1"`. A missing or unknown
marker, or merely relabelling an old rule/schema header, fails closed. The marker
identifies immutable policy, not additional mutable authority. Rule12 remains exactly schema28;
F5/F9, menu load and Recovery retain each saved generation without conversion.

Schema30/Rule14, Schema31/Rule15 and Schema32/Rule16 keep their exact distinct
markers and create/restore boundaries. Schema32 requires its deadline-dispatch
marker plus the inherited market/cardinal markers; the Rule15 coordination marker
is not a Schema32 field. Changed/missing/duplicate/mistyped markers or header-only
relabels reject before publication. Terrain remains unsaved immutable context and
is rederived from the live complete source map on restore. F5/F9 and Recovery use
the selected generation's full source, geometry, accounting and trip checks.

Schema33/Rule17 adds only its exact service marker and inherits schema32's fire,
market, cardinal, policy3, model and complete-map terrain identities. No additional
mutable saved authority exists. Missing/unknown/duplicate/mistyped markers,
cross16/17 restores and header-only relabels fail closed. Historical schemas1–32
retain their exact bytes and generation; F5/F9, normal menu load and Recovery
select the explicit33 path without migration.

Schema34/Rule18 adds the exact
`rules.deadline_food_dispatch: "authored-deadline-food-dispatch-v1"` marker and
inherits schema33's service/fire/market/cardinal identities. Separate
`create_original_deadline_food_dispatch` and
`restore_original_deadline_food_dispatch` paths retain source-bound terrain and
model validation. No queue, forecast, deadline or cache becomes saved authority.
Historical Rules1–17 and schemas1–33 remain exact, without migration. The
[OE47 assessment](oe47-food-reliability.md) records causal Food evidence, paid
controls and the independent gameplay and compatibility gates.

Schema35/Rule19 requires the exact
`rules.safe_demolition: "authored-safe-demolition-v1"` marker, all Rule18 markers
and a mandatory `original_production.safe_demolition` journal. Separate factories
and restore paths validate active plus retired purchase/courier order, source-bound
footprints, closed upkeep and extraction/trip conservation. At most eight retired
purchases fit within the existing lifetime collection limits. Retired rows own no
cells, inventory, residents, workers or future transport. Other kinds and any
unsettled or retained references are refused. Historical Rules1–18/schemas1–34
remain exact. See the [OE51 contract](../gameplay/oe51-demolition.md).

See [testing.md](../testing.md) for build/sanitizer setup. With a configured `build` and your own data:

```sh
ctest --test-dir build --output-on-failure -R '^original-'
cmake --build build --parallel 2 --target openemperor-original-longplay-acceptance
python3 tools/test_original_longplay.py --binary build/openemperor-original-longplay-acceptance --data /path/to/game --output .local/original-economy/oe32/longplay-check --scenario starter --ticks 20000
```

The [paid progression check](paid-progression.md) uses the same runner with
`--scenario progression` and a new output under `.local/original-economy/oe34/`.
It waits for the actual World goal, then measures at least 20000 additional ticks;
goal acceptance and long-term operating stability are reported separately.

`sh tools/play_original_economy.sh --help` documents the empty developer session;
the play guide covers the menu starter. Dedicated runners remain under
`tools/test_original_*.py`; [core comparison](core-parity.md) covers pinned fork checks.
`tools/original_economy_baseline.py verify` needs the immutable [baseline lock](baseline-lock.json)
and private reference; never regenerate hashes to conceal legacy changes.
Reports belong under ignored `.local/`. Missing data, synthetic controls, software
screenshots, native delivery and human acceptance retain separate statuses.
