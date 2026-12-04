# Curated core building previews

The current [OE61 inventory](rendering/oe61-original-building-visuals.md)
distinguishes source-qualified static bodies, generic core previews and named
authored fallbacks. Its separate schema4 adds the seven already typed industry
sources and Ancestor214; the core schema1 and all historical supplements retain
their exact roles and geometry. Original animation and stock/lifecycle variants
remain unreconstructed.

## Rule36 Agriculture state presentation (AGRI-MAC12)

MAC12 changes presentation in the explicitly selected Rule36 World only.
Rules1–35 retain their visual selectors. `AgricultureVisualState` prepares
bounded read-only descriptors from actual paid IDs, saved work/ready/pickup
histories, source associations, water, staffing, fire and physical cargo.
Drawing consumes these descriptors; an image or status overlay grants no work,
inventory, supply, occupancy or arrival. No World rule, save schema or migration
is added. The [Agriculture contract](original-economy/agriculture.md) retains
the distinction between observed source selectors and authored gameplay.

| Entity | Pixels / provenance | Actual state displayed |
| --- | --- | --- |
| Wheat, Millet, Cabbage, Soy and Hemp fields | Existing qualified [field banks](rendering/oe60-original-farm-visuals.md); mapping authored80 growth units to their stages is `AUTHORED` | Initial/growing/ready and subsequent resting/regrowth derive from the bound Field/Farm, not placement age. Rule36 Food and Hemp readiness80 retain the last qualified stage via the79 selector input; the overlay still shows actual80/80 and Food's separate harvest work. |
| Rice197 | Existing exact static paddy/topology art | Actual growth, readiness, harvest work and wet state are overlays. No unverified Rice growth bank is substituted. |
| Tea26, Lacquer27, Mulberry28 | Source quantity banks, canonical unharvested variation; authored80-to-quantity adapter | Actual bound plant growth, ready/picked cargo and regrowth. Lacquer stage5 occurs only at growth80; a selected source stage alone does not establish readiness or pickup. |
| Farmhouse and plantation sheds | Existing admitted source-qualified static bodies | Actual work, stock, workers and blockers appear separately; no Original operating-animation claim. |
| Pump203 / Ditch202 | Existing qualified static orientations and wet/dry banks | Actual World supply and blockage; any authored work indicator follows real saved counters, not an ambient clock. |
| Quay31 | Existing Original rasters with authored static pose order and anchors | Paid orientation, complete body/dock, actual Boat/cargo and work status; native31 animation registration remains unproved. |
| Food Warehouse | Existing curated core Warehouse pixels | Sole Food/Goods/Aux status and real incoming/return commitments. These pixels do not qualify native Model54 geometry; the inherited paid2×2 footprint remains exact. |
| Mill53 / FoodShop66 / Hunter Tent33 | Historical generic `AUTHORED` building or two-face Tent fallback | Existing paid5×5 /2×2 /2×2 footprints, actual processing/distribution/blockers. Source labels do not admit unrelated Original art. |

Missing or unsupported art uses an explicit authored fallback. Source packs
still require atomic complete SHA-256/path/geometry admission, eager decoding
and physical-asset deduplication within the unchanged combined64MiB budget.
MAC12 adds no Original pixels or texture allowance. New prepared procedural
meshes have at most128 triangles each, with at most82 paid body descriptors;
actor limits are documented in the [walker contract](walker-visual-profile.md).
Preparation occurs after World publication; frame/hover does no file access,
decode/upload, World mutation, route search or full-map preparation.

Drawing and picking share immutable prepared triangles, feet and painter keys.
Only authored mesh edges permit a one-display-pixel-per-axis SDL raster-rounding
envelope at1×/2×/4×; Original sprite alpha remains exact. This is no DPI, camera
or anchor offset. Submitted meshes retain their lifetime through selection of
that frame. Implementation coverage is not completed acceptance: final
actual-data/native/performance results belong in [testing](testing.md), and
human acceptance remains `NOT_RUN` until the user's post-MAC14 playtest.

## Rule41 readable building fallbacks

Tent33, SaltMine37, Mill53 and FoodShop66 have no admitted Original building
role, physical record or anchor in the existing compatibility profiles.
`OriginalModelMapping` identifies their authored gameplay separately from their
unknown art registration. No neighboring record/bank is inferred or registered.

Rule41 uses four independently drawn procedural bodies: a canvas hunting camp
with poles and entrance, a stone Salt pit with timber frame and pale material,
a multi-part Mill with grain handling and mechanical detail, and a Food Shop
with striped awning and counter. Normal titles use friendly building names;
F1 retains model IDs and the unqualified Original-art provenance. These are own
geometry, never Original pixels or an Original operating-animation claim.

The new renderer option defaults off. Rules40 and earlier retain their existing
selectors, geometry and text. Current bodies use their unchanged paid2×2 or5×5
footprint, shared front-cell ground anchor and ordinary painter key. Placement
uses the same prepared geometry at partial opacity. Actual mining/processing
work, pause, fire and supported Drain status come from the World; no animation
clock creates production. Salt's descriptor reads its sole supplement account
and real finite mining status. Salt retirement remains refused.

Every own mesh stays within128 triangles. Four immutable preview meshes add a
fixed CPU allowance of `4 * sizeof(AgricultureMesh)`, reported separately and
included in total retained mesh bytes. There are no new images, file reads,
decodes, uploads or texture allowances; the combined64-MiB asset budget remains
unchanged. Draw and pixel hit-testing share retained immutable triangles, with
only the existing one-display-pixel raster envelope. Transparent gaps do not
recover an invisible body merely from ground-cell ownership. Building tools
still use World cell placement, independently of pixel selection.

Actual before/after captures, native observations and remaining mouse/human
limits belong to the matching validation receipts; implementation alone is no
visual or native acceptance result.

## Playable Fishing static quay presentation (Rule28)

The explicit Rule28 mode appends the independent `fishing.json` supplement only
when built-in Original building art is selected. Historical building-profile
schemas and role numbers remain exact. The supplement refers to four authentic
`DATA/China_General.sg3` / `.555` rasters from `China_Husbandry.bmp`; no pixels
are bundled. All four images were decoded using the shared asset inspector and
opened for inspection. They depict the fishing-quay structure and dock in four
poses. **Their association, orientation order and anchors are AUTHORED static
presentation choices.** A native Model31 graphics selector, operating animation,
boat sprite family and whole-scene Original reproduction are not proved.

| World shore orientation | Physical record | Size | Authored front-cell anchor |
|---|---|---|---|
|0|724|158×120|79,100|
|1|721|158×107|79,87|
|2|722|158×121|79,101|
|3|723|158×134|79,114|

The shared bounded metadata reader checks both complete file SHA-256 values,
contained non-symlink paths, exact four ordered poses, unmirrored native Type30
side2/base12800 metadata, complete decoded geometry and authored front anchors
before atomic publication. The four images join the same eagerly deduplicated
physical pool and unchanged combined64-MiB budget. Invalid/missing metadata
retains the existing prepared art and a named Quay marker; custom building
profiles suppress this automatic supplement. F4 remains presentation only.

World owns the actual four body cells plus exterior dock, paid identity, boat
route, cargo and dock receipts. Selection outlines all five occupied cells.
The selected Quay shows its actual next route edges (bounded to256), current
fishing ground, dock, staffing, work, six-kind stock and delivery history. Route
segments and paid geometry are prepared after actual World publications/ticks;
rendering performs no path search. Hover water/land/dock outlines are prospective
geometry and never authorize purchase. Boat49 has no qualified clip in this
supplement: a clearly labelled authored hull marker uses the actual World boat
position and cargo, participates in the existing painter and selects its paid
owner. No visual choice grants Fish, arrival, staffing, occupancy or save authority.
Native scene/zoom and human acceptance remain separate from these static-image
observations and scripted SDL tests; see [testing](testing.md).

## Original-production static bases (OE52)

An independent optional metadata supplement supplies ten source-registered static
bases only in active Original production: Well72, Acupuncture208, Music211,
Acrobat212, Drama213, Daoist215, Buddhist217, Confucian219, Paper45 and Weaver47.
The [OE52 assessment](rendering/oe52-original-visuals.md) records validation and
remaining gaps; the [source contract](reverse/original-presentation-correction.md#original-production-static-building-bases)
records group/physical/geometry evidence. These do not extend the historical
13-role schema1 or change any World footprint, price, operation or save.

`optional_original_buildings` is independent of the existing core and House
supplements. Both General files must match their complete SHA-256 fingerprints;
all ten rows must agree with the shared General-slot2 registration resolver,
model/group/side table, native unmirrored Type30 geometry and full decoded image.
Missing, mismatched, unsafe or malformed metadata leaves the historical display
available. An explicit custom core profile suppresses automatic supplements.

Preparation uses the same physical image pool and existing combined64MiB RGBA
budget, including core, House and new bases. The existing Well1559 is shared.
There is no file, parsing, decoding or upload work in frame/hover selection. The
shared production entry selector supplies drawing, full-image alpha picking,
preview, roof attachment and diagnostics, with the existing front-cell painter
key and authored geometric anchor `[width/2,height-20]`. F4 retains the historical
fallback comparison. Source animation fields do not authorize an animation;
these are static representatives, with no recovered original pivot/timing or
whole-scene compositor parity claim.

## City-v16 rule 2: original Well and Herbalist

The exact six-file compatibility pack now supplies `well` **1559 (158×132, anchor [79,112])** and `health_post` **1580 (158×136, anchor [79,116])**, both in `China_Safety.bmp` group 8. Named original Model entries 72/207, traced EXE registrations, complete 2×2 Safety audit, visual motifs and original manual corroborate base Well / Herbalist identities with high confidence. HealthPost remains the simplified authored road service; no original medicine or Well-evolution mechanics are imported. [Audit and candidate table](reverse/original-presentation-correction.md).

Schema 1 optionally accepts `footprint_side: 1|2` on Well/HealthPost entries. Omission keeps the original strict side-1 contract. Both first decode and dedupe reuse require supported unmirrored Emperor Type-30, width `80*side−2`, base `3200*side²`. A declared 2×2 image therefore requires width 158 and base 12,800. Other role contracts remain unchanged. The active World rule footprint selects compatible entries; a mismatched explicit custom profile fails atomically, while mismatched built-in Safety roles use the legacy fallback. City-v14/15 and City-v16 rule 1 never draw these 2×2 sprites over one-cell authority.

All 13 entries / 12 distinct physical images load and upload eagerly, including the whole static Safety base/overlay. There is no per-frame file work, decoding or upload. Normal painter depth, front-cell ground, alpha-128 preview and full footprint selection are shared. Anchors are `[79,height−20]`, with no sprite hack or new pivot. Rule-2 unknown/missing visuals retain the two isolated authored renderers, given the derived footprint side; legacy scale/ground stays exact.

The earlier one-cell audits below are historical: they were incorrectly bounded for original identity and excluded all true 2×2 Safety bases. Their fallback conclusions still apply to legacy one-cell rules. The original Well/Herbalist assets are now identified for rule 2.

## Historical one-cell presentation

City-v15 optionally appends schema-1 `health_post`. It must be supported, unmirrored Emperor Type-30 with side 1, width 78 and a 3,200-byte base, checked on first decode and deduplicated reuse. It uses ordinary eager upload, independent role anchor, front-cell depth, F4 and alpha-128 placement. At that milestone the built-in pack had no Health Post selection: original-like HealthPost remained unresolved after the [bounded audit](reverse/health-post-visual-audit.md). The isolated authored timber/plaster pavilion remains available for legacy one-cell rules when a compatible custom image is absent; Health Worker stays a marker. Illness only adds a small render marker/optional House-footprint overlay; Household stages still select solely through effective World level.

City-v14 adds the optional schema-1 `well` role. It is loaded/deduplicated through the same assets layer, but requires an unmirrored supported Emperor Type-30 side-one footprint, width 78 and 3,200 base bytes, including when sharing an already decoded asset. Ground center follows `[39, image_height - 20]`; a 2×2 or classic-width image cannot stand in for the 1×1 Well. Old JSON profiles remain valid. The bounded original audit selected no convincing record, so the then-built-in metadata had eleven roles/ten unique textures and supplied no Well. **Original-like Well identity was unresolved at that milestone.** The current independent SDL fallback draws a stone basin, blue water, timber posts/beam and rope on the one-cell ground, without assets or uploads. F4 and custom profiles do not affect water authority. See [the bounded one-cell audit](reverse/research-log.md#city-v14-bounded-well-visual-audit-2026-10-02); current 2×2 identities are documented above.

`--building-visuals <profile.json>` supplies one optional, session-local display profile for `ClaySource`, `Pottery`, `Warehouse`, `Household`, `Farm`, `ServicePost`, `Market`, and `FireWatch`, plus optional City-v13 `household_level_0`, `household_level_1` and `household_level_2` entries. The menu uses the same **Building JSON...** picker. Missing roles retain diagnostic markers, so existing one-role, four-role and seven-role schema-1 profiles remain valid. F4 switches all configured building visuals on or off; F2 still controls walkers independently. Neither switch changes the World or a save.

The manifest belongs under ignored `.local/visuals/` and contains only references and preview choices, never pixels:

```json
{
  "schema_version": 1,
  "mode": "curated_building_preview",
  "buildings": {
    "clay_source": {"archive":"DATA/example.sg3","image_index":10,"ground_anchor":[79,76],"evidence":"Local visual choice; identity unverified"},
    "pottery": {"archive":"DATA/example.sg3","image_index":11,"ground_anchor":[79,120],"evidence":"Local visual choice; identity unverified"},
    "warehouse": {"archive":"DATA/example.sg3","image_index":12,"ground_anchor":[79,116],"evidence":"Local visual choice; identity unverified"},
    "household": {"archive":"DATA/example.sg3","image_index":13,"ground_anchor":[79,79],"evidence":"Local visual choice; identity unverified"},
    "farm": {"archive":"DATA/example.sg3","image_index":14,"ground_anchor":[39,41],"evidence":"Local agricultural preview choice"},
    "service_post": {"archive":"DATA/example.sg3","image_index":15,"ground_anchor":[39,28],"evidence":"Generic civic preview; profession unverified"},
    "market": {"archive":"DATA/example.sg3","image_index":16,"ground_anchor":[39,78],"evidence":"Local distribution preview choice"},
    "fire_watch": {"archive":"DATA/example.sg3","image_index":17,"ground_anchor":[39,59],"evidence":"Curated civic/watch-building preview; original building identity unverified"}
  }
}
```

Each `image_index` is a physical SG3 record, with no runtime-table translation. The parser rejects duplicate keys, unknown root/entry keys and roles, unsafe SG3 or resolved `.555` paths, unsupported or mirrored layouts, bad decodes, and anchors outside finite ±4096. The manifest limit is 1 MiB and deduplicated RGBA data is capped at 64 MiB. Each distinct selected asset decodes and uploads once per active profile; multiple buildings of one role share its texture. Replacing a live profile publishes the new texture set only after all assets have decoded and uploaded. A failed replacement keeps the current set.

`BuildingState.kind` determines the visual role; `BuildingId` is only a stable instance ID. In City-v10 and City-v11 the four core roles occupy 2×2 and use the front cell `origin+(1,1)` as projected visual ground. Farm, ServicePost, Market and FireWatch remain 1×1. The loader records the verified Type-30 square-base side from the physical record; these three added roles match their active 1×1 rule footprint. The placement formula remains `image_origin = screen(ground) − zoom × ground_anchor`. For a 78×40 Type-30 base at the bottom of an image, its OpenEmperor ground center is `(39, image_height - 20)`. No later renderer offset compensates this position. Thus the base covers `ground_y - 20` through `ground_y + 19` at 1× and the corresponding nearest-neighbor range at other zooms. A valid hover preview draws the image once with partial alpha and outlines the same logical footprint cell. Picking any occupied cell resolves the same entity, and selection outlines the full footprint. Hover creates no building and does not change World state. The shared ground-depth order mixes stored map images, roads, buildings and walkers, with projected x, layer and stable ID tie-breaks.

The locally selected first visual set (all `DATA/China_General.sg3`) is a **preview convention**:

| Sandbox role | Physical record | Type / image | Group | Ground anchor | Visible motif / evidence |
|---|---:|---|---|---|---|
| ClaySource | 2789 | Type 30, 158×92 | 17, `China_Industry_2.bmp` | `[79,76]` | Earth excavation with a lifting structure; plausible raw-material source, moderate visual evidence |
| Pottery | 2810 | Type 30, 158×140 | 17, `China_Industry_2.bmp` | `[79,120]` | Domed kiln and ceramic vessels; visually strong preview, existing choice retained |
| Warehouse | 637 | Type 30, 158×135 | 3, `China_StorNDist.bmp` | `[79,116]` | Roofed store with containers and loading platforms; visual and group-name evidence |
| Household | 1512 | Type 30, 158×96 | 7, `China_Housing.bmp` | `[79,79]` | Small inhabited thatched house; visual and group-name evidence, one static stage |
| Farm | 2415 | Type 30, 78×61 | 15, `China_Fields.bmp` | `[39,41]` | Cultivated green field; strong agricultural motif, generic static Farm preview |
| ServicePost | 2046 | Type 30, 78×48 | 11, `China_Government2.bmp` | `[39,28]` | Freestanding notice sign; plausible generic civic post, no original profession claimed |
| Market | 645 | Type 30, 78×98 | 3, `China_StorNDist.bmp` | `[39,78]` | Staffed two-level stall with displayed goods; strong distribution/market motif |

The original four are version-213, size-flag-2 records with 12,800-byte bases. The three added records are version-213, size-flag-1, 78 pixels wide and have 3,200-byte 1×1 bases. All seven have in-bounds internal color, no alpha payload and zero mirror offset, and all decoded through the normal loader. The three additions were inspected as full images at 1× and nearest-neighbor 4×. Independent synthetic SDL pixel tests use 78×61, 78×48 and 78×98 images with a distinct final 78×40 base and verify normal, translucent placement, panned, 1×, 2× and 4× rendering against logical-cell boundaries. Group names are search evidence, not original building IDs. The mappings and ground anchors are OpenEmperor presentation choices; they do not establish original pivots. Goods, recipes, footprints, rule version and saves are unchanged. See [the research log](reverse/research-log.md) for observations and limits.

A bounded source-value audit found no exact RGB555 `0x7c00` pixels in either the fixed Type-30 base or the Omega overlay of records 2789, 2810, 637, or 1512. Pottery 2810 reports `animation_sprites=0`, offsets `(0,0)`, speed ID 6; ClaySource 2789 reports 20 sprites, offsets `(28,-3)`, speed ID 5. The Warehouse and Household selections report no animation sprites. These fields do not establish frame associations, and no building-animation composition was added. The conspicuous red patches seen beside the buildings in the earlier sandbox capture were carried by overlapping flagged walker sprites, not by these four building payloads.

## Fire Watch presentation (2026-10-02)

The exact-fingerprint built-in pack uses physical record **383** in `DATA/China_General.sg3`, group 1 (`China_Aesthetic.bmp`, description `Aesthetics`). The complete decoded **78×79** image depicts a freestanding red-brick entrance house with a grey tiled roof, substantial side wall and visible dark entrance. It is a **curated civic/watch-building preview; original building identity unverified**. The small entrance/pavilion-like motif is a visual description, not an identification of an original fire station or a recovered asset registration.

Type 30, size flag 1, width 78 and uncompressed base length 3,200 establish its **78×40, one-cell foundation**. Internal color is in bounds, mirror offset and alpha are zero. Anchor **[39,59] = [39,height−20]** uses the decoded base center, with no crop, asset resizing or optical offset. Ordinary scene zoom is unchanged. The seven other role bindings and anchors, compatibility fingerprints, gameplay footprints and renderer are unchanged.

The previous physical record **921**, group 5 `China_Military.bmp`, 78×104/anchor [39,84], remains technically valid and correctly decoded. Its crenellated stone structure reads as a wall/fortification component in the actual city, so it is **rejected for FireWatch presentation**. Its prior audit is retained as historical evidence in [the research log](reverse/research-log.md#2026-10-02-firewatch-presentation-replacement).

A bounded local atlas reviewed 40 strict one-cell candidates in groups 1, 3, 5, 10, 11 and 14; Safety group 8 had no qualifying one-cell record. The strongest candidates 383, 384 and 1900 were compared in the production `SandboxView` on the user's existing Xia City-v13 save, at 1×/2×/4×, with one Watch near Houses and a second normally paid Watch between Pottery and Market. Record 383 has the clearest roof/entrance/side-wall silhouette; 384 shows more of an open passage, while 1900 reads as a low roof/platform and was rejected. Ground selection and road alignment require no correction. Adjacent Market artwork can partially obscure the second Watch under existing whole-image depth sorting; its base remains in the selected cell.

Native Cocoa-window review used a local ignored runner linked to the unchanged application objects, shared loader, compatibility detector and renderer. Keyboard Return cycled predefined camera/profile comparisons; native screenshots verified all three candidates at 1×/2×/4× and both final Watch locations. This is actual desktop visual review of the production city rendering, not an independent human perception study or a manual pointer-placement playthrough. Offscreen readbacks separately cover all 18 candidate/zoom/location combinations, with exactly equal World snapshots and eight shared building textures. Original pixels, atlas pages, screenshots, local profiles and the runner remain under ignored `.local/fire-watch-replacement/`, never in resources or Git.

`fire_watch` is optional in schema 1. Old profiles retain per-role fallback. Both first decode and deduplicated reuse enforce its one-cell foundation; sharing a prior two-cell core record cannot bypass validation. Kind-based selection, common ground-depth ordering, F4, partially transparent placement and one-cell selection use the existing renderer. Two Watch entities share one image and texture; priority and operation affect no visual geometry. Its FireInspector walker deliberately retains the diagnostic marker.

The selected Watch's panel starts with its ID, assigned/required workers, Running/Paused operation, priority, Inspector phase, current target and route status. Protection/burning counts explicitly say **City-wide**; there is no per-Watch visit attribution. Technical asset details require F1. Status and demolition text wrap without ellipsis, with the building list below the Watch status. The ordinary read-only demolition query supplies a derived blocker tag, never persisted. An active owned Inspector shows patrol, return, or interrupted-route guidance; other building blockers retain their exact stock/recipe/reservation/fire reason. Displaying or selecting the Watch never pauses it. Pause/priority/Demolish retain the ordinary command/hit/confirmation paths.

## City-v13 House evolution presentation

Schema **1** retains the legacy `household` entry and adds three optional role keys:

```json
"household_level_0": {"archive":"DATA/China_General.sg3","image_index":1512,"ground_anchor":[79,76],"evidence":"Curated OpenEmperor housing progression preview; original stage mapping unverified"},
"household_level_1": {"archive":"DATA/China_General.sg3","image_index":1516,"ground_anchor":[79,90],"evidence":"Curated OpenEmperor housing progression preview; original stage mapping unverified"},
"household_level_2": {"archive":"DATA/China_General.sg3","image_index":1520,"ground_anchor":[79,114],"evidence":"Curated OpenEmperor housing progression preview; original stage mapping unverified"}
```

For a placed City-v13 House, `SandboxView` queries only `World::household_level(id)` to select its asset. It never reconstructs demand history, spatial caps, capacity or taxes. A configured matching stage wins; otherwise `household` supplies that level, or the ordinary Household marker is drawn when both are absent. Thus legacy-only, partial-stage and stage-only profiles are valid. An explicitly malformed configured stage still fails; atomic replacement preserves the prior profile on failure. Unknown keys fail closed. City-v12 and earlier keep the single legacy role even when stages are configured. A valid fresh City-v13 placement preview uses Level 0 without creating a hypothetical World.

Each stage requires **Type 30, size flag 2, width 158, base length 12,800**: confirmed Emperor 2×2 geometry. Both first decode and deduplicated reuse enforce this constraint; classic 118-wide two-cell and larger foundations are rejected. All configured images are decoded/uploaded before publication. Roles sharing one physical AssetId share one texture while retaining separate anchors. At the housing milestone the built-in profile had eleven configured entries and **ten unique textures**, because legacy Household and Level 0 share record 1512. The current profile adds the two Safety entries, for thirteen roles/twelve textures. Runtime statistics count the selected stage role and actual unique uploads. A level switch adds zero decoding, uploads, file reads, BFS, route refreshes, commands or simulation ticks.

| Effective level | Physical record | Whole image | Ground anchor | Visible progression |
| --- | ---: | --- | --- | --- |
| 0 | 1512 | 158×96 | [79,76] | Simple rounded thatched hut |
| 1 | 1516 | 158×110 | [79,90] | Solid timber/stone house with grey tiled roof |
| 2 | 1520 | 158×134 | [79,114] | Larger plastered three-wing house with raised central room |

All are internal, unmirrored, alpha-free static records in group 7, `China_Housing.bmp`. Their decoded 2×2 base occupies the bottom **80 rows**. The existing visual ground is the front cell `origin+(1,1)`; its pixel anchor is **[79, height−20]**, not the overall base center. At 1× the base therefore occupies `ground_y−60…ground_y+19`, with horizontal extents `ground_x−79…ground_x+78`. The 158-pixel source retains its ordinary inset against the 160-pixel logical footprint. Independent synthetic bases at heights 96/110/134 verify these extents at 1×/2×/4×, after pan and with placement alpha. No crop, resize repair, mirroring or optical offset is applied. The old `household` [79,79] binding is deliberately unchanged for backward compatibility; its Level-0 alias has its own geometric [79,76] anchor.

The bounded Housing audit and native comparisons are recorded in [the research log](reverse/research-log.md#2026-10-02-house-evolution-visuals). The selected sequence is a **curated OpenEmperor housing progression preview**. Original Emperor stage assignment and pivot semantics remain unverified; the effective gameplay level remains OpenEmperor-authored.

Picking all four footprint cells resolves the same House ID at every stage. All stages use the same front-cell `WorldDrawKey` and whole-image depth ordering; taller images receive no special layer. The existing translucent desirability overlay leaves the artwork visible. Only reachable score/level combinations are tested: Poor permits Level 0 only, Neutral at most Level 1, Good any historically earned level. No impossible Poor/Level-2 World is fabricated. Fire overlays the current effective stage, and normal fire/demand may subsequently change it. Safe demolition uses the existing shared World query without a stage branch.

No visual stage is stored. Ordinary manual load and older autosave/recovery checkpoints derive the then-effective stage from their restored World. Synthetic SDL tests cover genuine supplied 0→1→2 development, 100 paid-command-driven reversals, exact snapshot stability while rendering/F4, zero additional render work, all-cell picking, overlay, burning-House safety, legacy/partial/absent-stage fallbacks, and failed replacement. Simulation, schemas, rule versions, economy and original data remain unchanged.

## Explicit Agriculture irrigation supplement

Rule26/schema42 independently selects the optional metadata-only
`irrigation.json` supplement. Rule24/25 and all historical visual-role/schema
selections remain unchanged. `--original-agriculture` and the A Agriculture
menu entry still select Rule25; `--original-irrigation` and the regular
G Agriculture Irrigation menu entry select Rule26. Presentation never upgrades
a save or enables irrigation in an older World.

`append_irrigation_visual_profile` uses the existing General archive registration,
resource-group resolver, SG3/555 decoder and deduplicated `BuildingVisualProfile`
image pool. Both complete General SHA-256 pins must match before publication.
Unknown/duplicate metadata, unsafe or linked paths, wrong group/orientation,
missing atlas members, non-native geometry, mismatched pixels and budget overflow
fail atomically. The existing combined64 MiB logical RGBA budget is unchanged;
there is no independent texture allowance for irrigation.

| Role | Source selection | Physical records | Geometry |
| --- | --- | --- | --- |
| Ditch202 wet | group`0x435`, offsets0–17 |672–689|Type30 side1,78×40/41/46|
| Ditch202 dry | same group, offsets18–35 |690–707|Same canonical variants in the separate dry bank|
| Pump203 orientation0 | group`0x439` |761|Type30 side2,158×110|
| Pump203 orientation1 | group`0x4b6` |745|Type30 side2,158×133|
| Pump203 orientation2 | group`0x4b7` |729|Type30 side2,158×131|
| Pump203 orientation3 | group`0x436` |777|Type30 side2,158×107|

The four physical orientations put water on the low-y row, high-x column,
high-y row and low-x column respectively. These are storage coordinates, not
new compass labels. The fixed camera uses source view0; no mirroring or runtime
rotation is introduced. Ditch cardinal N/E/S/W bits1/2/4/8 select source offsets
`15,6,7,2,8,1,3,10,9,5,0,13,4,12,11,14`; legal road crossings use16/17.
The independently interpreted selector and bank observations are documented in
[the agriculture source contract](reverse/original-agriculture-source-contract.md).
No original binary table or pixels are included in the supplement.

The40 complete static images consume **762,008 RGBA bytes**, before renderer
object overhead. Every image is prepared and uploaded outside drawing and hover.
The shared native front-cell anchor policy remains **AUTHORED presentation**:
`[39,height−20]` for Ditches and`[79,height−20]` for Pumps. Source animation
metadata associates15 following sprites with each Pump base, but cadence and
operating animation selection remain unproved. This supplement draws the static
base only and makes no Original animation or whole-scene parity claim.

Paid Ditch topology is prepared at World publication/command/road-revision
boundaries; a discarded view cache grants no construction or water authority.
The existing RoadDrag axial path builder supplies at most256 candidate cells
and delegates each batch to World. Hover/drag previews remain pure, coalesce
unchanged endpoints and revalidate the actual release. Valid Ditch previews use
the dry bank; preview pixels never imply existing supplied water. Pump previews
show the full2×2 body, eight required intake-water cells and two land cells.
Toolbar buttons and Shift-D/Shift-P/Shift-X/Shift-V/R keys share their action
path. Focus, UI release, Escape, right-click and layout/modal transitions cancel
the pending gesture through the existing input boundary.

Only `World::irrigation_ditch_wet` selects the wet bank. The overlay shows actual
supplied Ditches in blue and dry Ditches in brown; field outlines query the
bounded World irrigation status. Pump inspectors show staffing, intake,
operation/fire blockers and current supply. Crop/plant inspectors explicitly
identify inactive yield bonuses. Missing verified art retains a named authored
marker without fabricating supply. Source-image wetness does not become World,
Food, harvest, yield, staffing, occupancy or save authority. Native/human visual
acceptance remains separate from the scripted/direct-render tests.
