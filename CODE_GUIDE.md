# コードを読むための地図

2026-12-22・タイトルの章選択。序章からの本編は従来の開始状態を使用。第一章から第九章は `NewGame/JourneyChapter.hpp` の一覧と `StrategistJourney::StartAtChapter` で軍議から始める。第二章は汴水の先陣。開始章より前の勝敗や信頼は付与しない。セーブ35の `chapterStart` が0なら通常の自動記録（スロット3）、途中開始なら章選択用（スロット4）を使用。手動枠に保存してもこの区別を維持する。

- `TacticalChapterMenu.cpp` がタイトルの番号選択と決定、`TacticalCheckpoint.cpp` が自動保存先を担当。F6で両方の自動記録を読める。
- `tests/JourneyChapterTests.cpp` で全開始章から赤壁へ。UEの確認は `-GunyuSmoke -GunyuChaptersOnly -GunyuCheckpointQA`、タイトルの確認は `-GunyuCapture -ChapterMenuQA` を指定する。


2026-12-22・徐州の後は下邳、官渡、汝南、博望坡、長坂、赤壁の順。軍議の上部で今回の指揮先を選ぶ。劉備側の三将を操作しつつ、一戦ごとに別の陣営から任務を引き受けられる。烏巣救援は史実IF。戦後はF3で指揮先を確認できる。

- `NewGame/JourneyMission.hpp` の `Invitation` が招く陣営を決める。`JourneyPatron.cpp` は任務、親密度、下邳から汝南までの会話を担当。`JourneySouth.cpp` は増援、勝敗、赤壁後の分岐を担当する。
- `TacticalCouncilSceneInterface.cpp` の二つのボタンから `PickPatron` を呼ぶ。軍議中は選び直せる。出陣後は固定。親密度は過去の戦績から算出し、軍議の操作回数は数えない。
- セーブ34に陣営と追加三戦の記録を保存。旧33の博望坡以降は番号を移し、飛ばした三戦を未収録とする。`tests/JourneyXuzhouTests.cpp` で16通りの指揮先と難易度・進路の組み合わせを確認。`-GunyuSmoke -GunyuXuzhouOnly -GunyuChibiOnly` は各軍議で招きに応じて保存・再開し、赤壁まで進む。


2026-12-15・追撃は `NewGame/TacticChain.cpp` の Resolve で三手目の突破後に判定し、四手目として既存の牽制を実行する。戦法記録では combo 4 で識別。`-GunyuSmoke -GunyuChainDeskOnly` で初陣と追撃用の固定配置を確認する。`-GunyuCapture -GunyuSimple -FirstExperience=2 -ChainDesk=5` は二人から選べる配置、4 は追撃確定後の作戦図、6 は四撃目の再生確認用（6 の場合は `-GunyuCinema` を追加して時計を止める）。

2026-12-15・作戦図の下書きは `TacticalChainDesk.cpp` で管理。通常の手動指揮から `StrategistJourney::Preview` で見える情報だけを使い、確定時に戦況と実行可能性を照合して `DispatchQueuedChain` に渡す。`TacticalChainDeskInterface.cpp` は選択と確認、`TacticalChainDeskMap.cpp` は六角マス・移動先・地形の描画。`TacticalChainOverlay.cpp` は通常画面の戦法ごとの予測位置を結ぶ。検証は `-GunyuSmoke -GunyuChainDeskOnly`、撮影は `-GunyuCapture -GunyuSimple -FirstExperience=2 -ChainDesk=1`（0は誘導の試算、1は誘導後、2は突破の試算、3は三手を決定）。

2026-12-14・`TacticalChainFinish.cpp` は同じ敵に続けて決まった二手・三手の公開兵数から実損を集計する。`TacticalCinematicRead.cpp` は最後の命中後、`TacticalPlayback.cpp` は再生終了時に参照する。`TacticalRankBreak.h` で兵と土煙の動きを同期する。初陣の戦後会話は `TacticalEpisodePresentation.cpp` で保存済みの戦法順と勝敗から復元する。`-GunyuSmoke -GunyuFirstExperienceOnly` で分岐を検査し、`-GunyuCapture -GunyuSimple -FirstExperience=2 -FirstRoad=0 -ChainFinish=0` の末尾を 0〜3 にすると、伏兵・突破・三連鎖の戦後・二連鎖の戦後を撮影できる。

2026-12-14・`TacticalTeamProposal.h` が発動順と戦法から武将の台詞を決める。`TacticalBattleChoices.cpp` は戦闘予測と同じ命令列から `TeamProposal` を作る。`TacticalFirstExperience.cpp` で初陣の出陣報告に限り自動表示し、通常は `TacticalBattleFeed.cpp` が「連鎖」に触れた間だけ表示する。発見直後のひと言は `TacticalCommandGuide.cpp` が今の指揮で捕捉した対象に限って出す。テストは `-GunyuSmoke -GunyuFirstExperienceOnly` と `-GunyuSmoke -GunyuChoicesOnly`。二人の提案は `-GunyuCapture -GunyuSimple -FirstExperience=3 -FirstRoad=0 -HoverChoice=1` で撮影。

2026-12-14・`TacticalBattleChoices.cpp` は敵が見えていないとき、関羽が潜伏中なら軍議の担当・継続命令・行動状況を見て偵察役を提案する。`TacticalAmbushCallTests.cpp` で提案と再準備、待機、予約や自動指揮の優先を確認する。

2026-12-14・`TacticalRealtime.cpp` が指揮の更新前後を `TacticalAmbushRead.h` の `Observe` に渡す。敵の隣接を観測できる間は一度だけ待機を伝え、実際に潜伏に移ったときだけ準備完了を伝える。`TacticalPlayback.cpp` は演出完了時の指揮モードと節目停止設定を参照。`TacticalBattleFeed.cpp` が武将の応答欄に表示する。テストは `-GunyuSmoke -GunyuFirstExperienceOnly`、撮影は `-GunyuCapture -GunyuSimple -FirstExperience=3 -FirstRoad=0 -AmbushCall`。撮影用に敵を後退させて再準備を試す。後退前の待機を撮る場合は `-AmbushBlocked` も指定する。

2026-12-14・`TacticalAmbushRead.h` は現在の潜伏と地形、見えている敵から伏兵役の札と助言を作る。軍議の担当履歴は準備判定に使わない。`TacticalBattleChoices.cpp` と `TacticalTacticTargets.cpp` は予測結果の `setupPercent` を読んで連鎖倍率と区別する。`TacticalDutyProgress.cpp` は担当の森に着いている伏兵役にその場で準備を指示する。`-GunyuSmoke -GunyuFirstExperienceOnly` で連鎖と単独の戦果、再指示、保存復元を比較できる。

2026-12-14・`TacticalPlayback.cpp` が単独戦法の再生終了時に一時的な指揮周期を記録。`TacticalOfficerReply.h` は直前の結果と、観測中の同じ敵への単独案から応答を決める。`TacticalBattleFeed.cpp` と `TacticalBattleChoicesInterface.cpp` が台詞と対応する選択肢を表示。保存形式と戦法計算は変更しない。`-GunyuSmoke -GunyuFirstExperienceOnly` で実行と再読込を検証し、`-GunyuCapture -GunyuSimple -FirstExperience=3 -FirstRoad=0` で誘導後の関羽、さらに `-AcceptReply` で伏兵後の張飛を撮影できる。

2026-12-14・通常攻撃の比較は `TacticalBattleChoices.cpp` で実行候補ごとに参加順、兵の損耗、士気合計、行動が残る武将を作る。`TacticalBattleChoicesInterface.cpp` が単独と連鎖を同じ順序で表示し、`TacticalChainOverlay.cpp` は候補の版が一致するときだけ地図に参加隊の線を描く。烽火の援護は専用の内容を維持。`-GunyuSmoke -GunyuSupportComboOnly` で検証し、`-GunyuCapture -GunyuSimple -FirstExperience=2 -FirstRoad=0 -HoverChoice=1` で初陣の連鎖を確認できる。

2026-12-12・戦場の武将札は `TacticalRosterInterface.cpp` の `PointedUnit` と `PickRosterOfficer` が位置の確認と選択を扱う。`TacticalLabelLeaders.cpp` は描画用の線だけを強調し、札の配置や命令に触れない。`-GunyuSmoke -GunyuLabelsOnly` で武将欄・地図のマウス操作と状態保持を検証。実画面は `-GunyuCapture -GunyuSimple -GrandPreview=5 -GrandPhase=3 -GrandOrder=2 -GunyuLabelRead` で陽人の反撃時を確認できる。

2026-12-12・行軍の表示は `TacticalMarch.cpp` が三隊の観測済み経路と最終指示を読み、`TacticalMarchRead.h` が選択隊の目的地札を組み立てる。`TacticalLabelLayout.cpp` と `TacticalMapLabels.cpp` が経由地の配置と目標札への統合を担当。確認には `-GunyuSmoke -GunyuMarchPlanOnly` と `-GunyuSmoke -GunyuPreludeOpeningOnly` を使う。`-GunyuCapture -GunyuMarchPlan -GunyuLabelRead` で河港の配置を検証し、`-GunyuMarchMenu` を加えると計画画面を撮影できる。

2026-12-12・`TacticalMapLabels.cpp`／`TacticalRosterInterface.cpp` が既存の `Officers.DutyBadge` を戦場へ表示。`TacticalLabelLayout.cpp` は演出中の実行動を優先し、停止時の命令と伏兵・連鎖予約を区別する。`GunyuPreludeOpeningOnly` で両策の担当・停止／再開・伏兵への新しい行軍・閲覧時の状態保持を確認する。

2026-12-11・`TacticalCouncilPlanRead.h` は現在の公開された担当から役割・最初の一手・地図の焦点を読む。`TacticalCouncilScene*` が短い序章の軍議へ接続。`GunyuPreludeOpeningOnly` で採用後の地図焦点と状態保持を検証。

出会いの確認：`-GunyuSmoke -GunyuFirstExperienceOnly` で実際の二択から初陣・次章を検証。`-GunyuCapture -FirstExperience=0 -EncounterPage=0`（0〜2）で各話者の画面を確認。個人セーブと分けたUserDirを指定する。

2026-12-11・`TacticalJourney.cpp` が出会いの作戦候補を共通 `PreludeOpening` から作成し、コピー上で準備可能性を確認。`TacticalEncounterInterface.cpp` は大きい二択と一人の台詞を表示。

2026-12-11・OP採用映像も `Film/production-v1.json` の区間表から生成。32.6秒、英雄登場21.2秒、最終文24.2秒、タイトル29.1秒。音声区間欠落と語り終了後の無音もレンダー時に検証。

2026-12-09・OP終盤：`production-v1.json` の音声区間をスコア・字幕生成で共有。`TitleReveal=32.5` で映像上にタイトルを出し、36秒に操作を表示。最後の動画フレームをメニュー背景へ保持。

2026-12-09・OPスコア：`Unreal/Tools/opening_score.py` が `Film/score-v2.json` の場面別カーブ、EQ、語りに反応する音量低下を適用。`render_opening_movie.py --audio-only` で既存映像のビット列を保って音声を差し替える。

2026-12-09・本編BGM：`TacticalMusic.*` が場面の読取り・2声のクロスフェード・曲末の繰返し・音量設定を担当。`TacticalMusicController.cpp` が公開PresentationとOP・フォーカス・演出に接続。素材の準備と取込は `prepare_selected_music.py` / `import_selected_music.py`、実音声検証は `test_music.ps1`。[仕様と復元](SELECTED_MUSIC.md)。

2026-12-09・動画OP：`TacticalOpeningSequence.*` がローカルMP4のデコード・音声・停止・ミュートを管理。`TacticalOpening.cpp` は入力復帰と実再生QA、`TacticalOpeningTimeline.*` は編集後の時刻と語り。元動画と編集区間は `Unreal/ArtSource/Opening/Film`、再編集は `Unreal/Tools/render_opening_movie.py`。旧Rescueの描画は現行の起動OPから呼ばない。[現行仕様](OPENING_PRESENTATION.md)。

旧OPのコード：`TacticalOpeningRescue.*`・`TacticalOpeningRescuePaint.*` は救援説明の制作履歴として残る。現行の起動では呼ばず、動画OPの再生・検証は冒頭の項目を参照。

OPの検証：`TacticalGrandOpeningTests.cpp` は動画OPのタイムライン・途中終了・本編の状態保持を確認。既存の `TacticalOpeningTests.cpp` は序章の作戦用として維持。実デコーダーの検証は `TacticalOpening.cpp` のMovieQAを使う。

2026-12-07：`TacticalReadingPane.h` が軍議・ノベル・序章の本文を共通化。全文をページの識別に使い、文字送り中のスクロールを維持し、新しい台詞で先頭へ戻す。`TacticalCommandsInterface` が自動指揮・速度を固定し、`TacticalBattleFeed` は報告と操作案内を上下へ分離。`TacticalChrome.h` と `TacticalCommandOverlayLayout.h` が操作欄・地図の札・報告欄の共通座標を持つ。

2026-12-02：UEの `TacticalTacticImpact.*` が実行前の公開された戦法の読みを `FVisualUnit` へ控え、各手の実際の新規混乱を読む。`TacticalBattleResponse` は命中後、`TacticalMissionMoments` と `TacticalPlayback` は完了・スキップ後の短い応答へ接続。`TacticalTacticImpactTests.cpp` と `TacticalTacticImpactQA.cpp` が純粋な読みと実戦を分けて確認する。演出用の追加項目は保存しない。[仕様](TACTIC_READ_AND_RESPONSE.md)。

2026-12-02：`JourneyTacticRead.*` が捕捉情報と公開された移動予測から戦法の対象・範囲・対処を読み、日時付きの実発動報告から現在の通知と再使用の目安を再構成する。`StrategistJourneyAI.cpp` と報告文を共有。UEの `TacticalEnemyPresentation`・`TacticalEnemyInterface` が敵情と範囲へ接続し、`TacticalTacticReadTests.cpp` が再生前後・保存・実抑制を確認する。[仕様](TACTIC_READ_AND_RESPONSE.md)。

2026-12-02：`JourneyNpcTactics.*` が全NPCの観測・戦法条件・指示を扱い、`StrategistJourneyAI.cpp` の通常更新が実発動へ接続する。`CampaignDailyCombat.cpp` は火計の明示した狙い、`BattleIntelligence.cpp` は見えている継続効果を扱う。UEの `TacticalEnemyPresentation`・`TacticalEnemyInterface` と `TacticalPositionInterface` が敵情報と誤解しにくい配置表記へ接続。[仕様と検証](ALL_OFFICER_TACTICS.md)。

2026-12-02：`JourneyCoordinatedRelief.*` が守備地点・二隊の準備・同じ周期の交代を扱い、`JourneyRealtime::Resolve` が通常の衝突判定と実移動へ接続する。UEの `TacticalMissionMarch` が入口、`TacticalReliefApproach` が守備隊を残す準備、`TacticalReliefCommands` が確定。保存32は明示連携だけを記録し、旧31の動作を保つ。[仕様と検証](COORDINATED_RELIEF.md)。

2026-12-01：`JourneyCommitment.*` が現在の持ち場・離れる注意・残量を読む。UEの `TacticalPresentation.cpp`・`TacticalRosterInterface.cpp` が武将カードへ、`TacticalDecisionBrief.*` が三人の任意選択へ、`TacticalMissionMarch.cpp` が両方の旗と潜伏の保護へ共有する。候補のスナップショットは表示用で保存形式を増やさない。共通 `JourneyCommitmentTests.cpp` とNativeの判断・行軍検証が確認する。[仕様](OFFICER_COMMITMENT_AND_TAKEOVER.md)。

2026-12-01：`JourneyXuzhouOpportunity.*` が橋の周囲の現捕捉敵と前後の移動を読み、視界喪失や撃破を転進と区別する。UEの `TacticalMissionRead.cpp` が橋札と目標案内へ、`TacticalDecisionMoment.*` と `TacticalRealtime.cpp`・`TacticalAutoBattle.cpp` が再生後の伝令と任意停止へつなぐ。`JourneyXuzhouOpportunityTests.cpp` と `TacticalXuzhouQA.cpp` が実移動と操作を確認する。[仕様](XUZHOU_BRIDGE_OPPORTUNITIES.md)。

広宗の主人公の戦後応答は `JourneyStrategyLegacy.cpp` の `StrategyLegacyMemory(j,3)` を短い戦後と `JourneyGrandStrategyDrama.cpp` が共有。話者0〜2は従来の三人。`JourneyStrategyLegacyTests.cpp` は勝敗それぞれの場面に同じ応答が存在することを確認する。

2026-12-01：`JourneyXuzhouRoles.*` が一度だけの実渡河、決着時の旗、追加信頼と三人の応答を扱う。`RecordBattleMove` と `CompleteBattleReview` が実行時の入口。`JourneyArchiveBattle.cpp` は保存31の末尾へ記録し、旧30以前を無記録として読む。UEの橋札・戦後は同じ記録を読む。`JourneyXuzhouRoleTests.cpp` と `TacticalXuzhouQA.cpp` が実行・表示・移行を検証する。[仕様](XUZHOU_ROLE_MEMORY.md)。

2026-12-01：`JourneyXuzhouRead.*` が現在の旗・混乱・捕捉中の交戦・味方の進路占有を読む。`JourneyXuzhou.cpp` の本隊移動と義兵の譲り合い、`JourneyAutoEngagement.cpp` の援護先、`JourneyMissionImpact.cpp` の任務への戦法説明、UEの `TacticalMissionRead.cpp` が共有。`JourneyXuzhouReadTests.cpp` と `TacticalXuzhouQA.cpp` が状態・実進行・表示を検証する。[仕様](XUZHOU_RELIEF_CLARITY.md)。

2026-12-01：第三章の入口は `JourneyXuzhou.cpp`、軍議と戦後は `JourneyXuzhouDrama.cpp`。`BeginXuzhou` は洛陽の完了から移り、既存の最低兵站を使う。地形は `JourneyBattlefield.hpp` の `XuzhouRelief`、保存30は `JourneyArchiveBattle.cpp`。`JourneyYangrenYield.cpp` の譲り合いを徐州にも適用。共通の `JourneyXuzhouTests.cpp` とUEの `TacticalXuzhouQA.cpp` が実連戦を確認する。[仕様](XUZHOU_STORY_CHAPTER.md)。

2026-11-30：`JourneyMissionImpact.*` が公開された戦法予測から任務への効果、`JourneyStrategyLegacy.*` が広宗の方針・信頼差・次戦の伝令隊と記憶を読む。保存29の互換は `JourneyArchiveBattle.cpp`。UEの `TacticalStrategyExperienceQA.cpp` が六項目の実操作、`TacticalPlaytest*` が任意の三問、`tools/playtests/summarize_strategy.py` が自動検証を混ぜない集計。共通21テスト。[仕様](STRATEGY_STORY_EXPERIENCE.md)。

2026-11-30：`JourneyBattleChoices.cpp` が複数の初手と公開された指揮崩しを評価。`JourneyChoiceTradeoff.*` が仮の実行と武将ごとの費用・残量・残す戦法候補を読み、`JourneyReserveWork.cpp` も共有する。表示は `TacticalBattleChoices.cpp`、共通確認は `JourneyChoiceTradeoffTests.cpp`、通常ボタンの検証は `TacticalBattleChoicesTests.cpp`。[実装範囲](TACTICAL_CHOICE_TRADEOFFS.md)。

2026-11-30：`JourneyBattleMomentum.*` の `ReadBattleMomentumForecast` が仮計算から公開された全波及先を読み、`JourneyAutoTactics.cpp` と戦法カードが共有する。候補は `ReadBattleMomentumNeighbours`。UEは `TacticalEnemyPresentation.cpp` の条件と候補、`TacticalChainOverlay.cpp` のカードの点線、`TacticalBattleMomentum.cpp` の実観測への応答。`JourneyMomentumDecisionTests.cpp` が実連鎖と自動判断・未知情報の境界を検証する。[仕様](MOMENTUM_DECISION_UPGRADE.md)。

2026-11-29：`JourneyBattleMomentum.*` が指揮の旗と近隣への一度限りの波及、`JourneyCampaignOverview.*` が五章の実履歴。UEの `TacticalBattleMomentum.cpp` が実再生後の応答、`TacticalCampaignChronicle.cpp` がF3の戦役記録、`TacticalCampaignFlow.h` が汴水から陽人の軍議への正規処理の接続。保存28。[仕様・移行・検証の範囲](WAR_CAMPAIGN_UPGRADE.md)。

2026-11-29：実際の戦法から本隊の前進・敵地の占有への応答は `TacticalBattlePayoff.cpp`、本隊の停止原因は `JourneyLuoyangGate.*` の `ReadLuoyangColumn`。三案の本隊配置と履歴由来の声は `JourneyCouncil.*`。`JourneyCommandClarityTests.cpp` が不可理由・無駄な費用・視界の境界を検証する。[六項目の改修](TACTICAL_PAYOFF_AND_COUNCIL_ROUTES.md)。

2026-11-29：`JourneyCouncil.*` が三人の提案・初期配置・追撃隊の再登場、`JourneyReserveWork.*` が視界を増やさない温存役の予測、`JourneyLuoyangGate.*` が確認済みの入城と有料の露払いを担当する。UEの `TacticalCampaignCouncil*` が軍議、`TacticalPlaytest*` が任意のローカル試遊記録。保存27。[仕様と互換](PACING_DECISIONS_AND_PLAYTEST.md)。

危機から対象・本隊・旗を見る入口は `TacticalCommandFocus.cpp` と `TacticalCommandFocusInterface.cpp`。通常の戦法欄の省スペース表示は `TacticalManualTactics.cpp`。実際の洛陽入城列は `NewGame/JourneyLuoyangGate.cpp`、開門後の敵後衛は `StrategistJourneyAI.cpp`、軍勢の後続列と門扉は `TacticalFollowingRanks.cpp`。`TacticalCommandFocusQA.cpp` は操作・捕捉・実進行の検証。 [仕様と新旧保存の区別](COMMAND_AND_LUOYANG_UPGRADE.md)。

初陣から陽人の16経路の実連戦・保存は `tests/JourneyCampaignArcTests.cpp`。援護隊と反撃騎兵は `JourneyCampaignSupport.cpp`、森の護衛は `JourneyYangrenEscort.cpp`、本隊の通り道は `JourneyYangrenYield.cpp`。実攻撃の確認記録は `BattleIntelligence.cpp`。三段階表示は `TacticalBattlePhases.cpp` / `TacticalBattlePhasesInterface.cpp`、陽人の盤外陣営は `TacticalYangrenScenery.cpp`、Unrealの検証は `TacticalCampaignArcQA.cpp`。保存版26を維持する。[担当と仕様](CAMPAIGN_ARC_UPGRADE.md)。

節目の比較と引取／再開は `TacticalDecisionBrief.cpp`、画面は `TacticalDecisionBriefInterface.cpp`。`TacticalDecisionBriefQA.cpp` は実際の転進と汴水の勝利から検証する。短い戦後に実際の救援者を選ぶのは `TacticalEpisodePresentation.cpp`、その台詞は `NewGame/JourneyCoalitionDrama.cpp`。[状態と保存の境界](DECISION_AND_AFTERMATH_FLOW.md)。

広宗→汴水の8通りの進行は `tests/JourneyWarFlowTests.cpp`。義兵の通常鼓舞は `JourneyStrategicResponse.cpp`、帰還隊と主力の退避先競合は `JourneyCoalitionYield.cpp`。捕捉後の任意停止は `TacticalDecisionMoment.cpp`、実発動への人物の反応は `TacticalMissionResponse.cpp`、広宗の盤外陣営は `TacticalMapScenery.cpp`。保存版26を維持する。[詳細](WAR_FLOW_AND_EARNED_SUPPORT.md)。

中央への集中に対する敵の転進と、次戦の義兵の条件は `NewGame/JourneyStrategicResponse.cpp`。両側の観測を使う `StrategistJourneyAI.cpp` と、隊を準備して通常移動する `JourneyCoalitionBattle.cpp` が入口。次の軍議は `JourneyCoalitionDrama.cpp`、温存する隊は `TacticalBattleChoices.cpp`、公開状態に沿う隊列は `TacticalSoldierMotion.cpp`。[仕様・保存・検証](STRATEGIC_RESPONSE_AND_MEMORY.md)。

街道の出会いは `TacticalNovelArt.cpp` / `TacticalEncounterInterface.cpp`。通常画面の敵情は `TacticalEnemyInterface.cpp` が既存の捕捉情報を使う。現在の操作・予約・残る行動の案内は `TacticalCommandGuide.cpp` で作り、`TacticalBattleFeed.cpp` へ表示する。[実装と情報の境界](OPENING_SCENE_AND_COMMAND_FLOW.md)。

序章の出会いでの道の採用・合法な単独初手・任意の戦後会話は `TacticalFirstExperience.cpp`。通常の配置と予約・発動へ接続する。`TacticalFirstExperienceTests.cpp` は実勝利と保存復元を含む検証、`TacticalFirstExperienceQA.cpp` は実進行による描画用の準備。`TacticalEncounterInterface.cpp` の二択と `TacticalJourneyInterface.cpp` の任意会話が入口。[仕様と範囲](FIRST_EXPERIENCE_UPGRADE.md)。

目標への一隊の行軍は `TacticalMissionMarch.cpp`、押し始めた提案の保持は `TacticalCommandsInterface.cpp`。経路は共通ルールの既存 `JourneyRealtime` を使う。大会戦の節目は `TacticalDecisionMoment.cpp`、汴水を含む停止表示は `TacticalMissionRead.cpp`。戦後の短い応答は `TacticalEpisodePresentation.cpp` が実際の本幕から読み、`TacticalJourneyInterface.cpp` が人物の言葉と次戦への効果を示す。`TacticalMissionMarchTests.cpp` が行軍・保存・捕捉・実会戦・自動の停止を確認する。[仕様](BATTLE_JOURNEY_FLOW.md)。

現行の4枚企画書は `Docs/企画書`。編集可能なPPTXの生成元は `tools/presentations/build_core_pitch.mjs`。プロジェクトの既存美術と実際のUnreal画面を使い、実装済みと将来構想を分ける。通常指揮の「移動後の戦法」は `TacticalCommandsInterface.cpp` → `TacticalPositionInterface.cpp`、広宗の戦後概要は `NewGame/JourneyCampaign.cpp`。ゲーム全体の改善項目は `IMPROVEMENT_ROADMAP.md` で管理する。

指揮欄の役目の集約は `TacticalCommandsInterface.cpp`、戦法操作と顔は `TacticalManualTactics.cpp`、単独／連鎖カードは `TacticalBattleChoicesInterface.cpp`。`TacticalSettledTarget.h` は捕捉中の対処済みの相手を読み、`TacticalBattleChoices.cpp` が自動追撃提案と古いカードだけを止める。`TacticalMissionTarget.h` は役目の敵の明示的な選択と、古い押下や行軍先指定への割り込みを防ぐ。[役目と戦法の指揮欄](COMMAND_PANEL_READABILITY.md)。

広宗の現行見本は `NewGame/JourneyPlanExample.cpp`、軍議の五地点は `TacticalPreparationMapRead.cpp`。`TacticalGrandStrategy.cpp` は公開した `PlanGrandAllies()` から実際の一歩を読み、救援・前陣維持・本隊合流・本陣攻略を案内する。道・旗・検証の入口は [広宗の地形と役目](GUANGZONG_BATTLE_READABILITY.md)。

陽人の方針別の案内・孫堅の移動予定は `TacticalYangrenStrategy.cpp`。現行 `YangrenCounter` の街道は `TacticalMapRoads.cpp`、辻と合流点の旗は `TacticalFortifications.cpp`、軍議の地点は `TacticalPreparationMapRead.cpp`、現行の勝利条件を伝える配置見本は `NewGame/JourneyPlanExample.cpp`。`TacticalGrandBattleQA.cpp` で両方針の実反撃・勝利と表示の境界を確認する。[陽人の地形・合流・反撃](YANGREN_BATTLE_READABILITY.md)。

部隊札の実寸と空行の整理は `TacticalMapLabels.cpp`、優先配置は `TacticalLabelLayout.cpp`、札の縁と線のデータは `TacticalMapLabelLayout.h`、接続線の描画は `TacticalLabelLeaders.cpp`。`TacticalLabelLayoutTests.cpp` で描画後の寸法・対応・選択・保存不変を確認する。[密集した会戦の札](BATTLE_LABEL_READABILITY.md)。

汴水の西岸到着は `JourneyCoalitionBattle.hpp/.cpp` の `CoalitionReturnReached` を実判定と表示で共有する。二隊の進捗と移動予定は `TacticalCoalitionBattlePresentation.cpp`、進路は `TacticalMarchOverlay.cpp`、公開地形の橋は `TacticalCrossingLandscape.h`。旧 `TacticalPortLandscape.h` はこの共通名へ変更した。[汴水の橋・旗・味方の進行](COALITION_BATTLE_READABILITY.md)。

河港の橋の公開地形は `TacticalCrossingLandscape.h`、開戦時の橋名と実突破者・占領案内は `TacticalPortAssault.cpp`、軍議の助言は `TacticalPreparationMapRead.cpp`。道・岸・橋の板と地面は既存の地形ファイルへ分け、`TacticalPortReadingQA.cpp` と `TacticalMapDetailTests.cpp` で実進行と描画の不変を確認する。[二つの橋と占領](PORT_BATTLE_READABILITY.md)。

序章の街道と出口の美術は `TacticalMapRoads.cpp` / `TacticalFortifications.cpp`、実際の森林境界から作る落ち葉は `TacticalPreludeGround.h`。`TacticalMapDetailTests.cpp` が経路の切替・選択・保存の不変を検証する。[地形と推定線の改良](PRELUDE_LANDSCAPE_READABILITY.md)。

序章の二案と明示的な担当採用は `JourneyPreludeOpening.hpp/.cpp`、実記録に応える戦後は `JourneyPreludeAftermath.cpp`。UEの入口は `TacticalPreludeOpening.cpp` と `TacticalCouncilScene.cpp`。共通検証 `JourneyPreludeOpeningTests.cpp` と実エンジン `TacticalPreludeOpeningTests.cpp`。[二案・操作・互換性](PRELUDE_FIRST_DECISION.md)。

手動戦法の常設欄と停止中の即時発動は `TacticalManualTactics.cpp`。会戦の実記録の差分は `TacticalGrandMomentRead.cpp`、再生終了後の公開は `TacticalGrandMoment.cpp`、肖像とカメラは `TacticalGrandMomentInterface.cpp`、合図の波は `TacticalGrandMomentOverlay.cpp`。`TacticalManualTacticsTests.cpp` / `TacticalGrandMomentTests.cpp` が実指揮・連鎖・保存不変・演出の先取り禁止を確認する。[操作と条件](GRAND_COMMAND_PRESENTATION.md)。

連合戦の現行入口は `JourneyCoalitionBattle.hpp/.cpp` と `JourneyCoalitionDrama.cpp`。二方針の11部隊・救援・橋の実帰還を扱う。表示は `TacticalCoalitionBattlePresentation.cpp`、保存版26、共通検証 `JourneyCoalitionGrandTests.cpp` と実エンジン `TacticalCoalitionGrandQA.cpp`。[汴水の実装](COALITION_GRAND_BATTLE.md)。

現在の新規本編は初陣→広宗→汴水→陽人→洛陽。序章の合流と任意の従来進行は `NewGame/JourneyPrelude.cpp`、陽人の方針・反撃は `JourneyYangrenBattle.hpp/.cpp`、本幕は `JourneyYangrenDrama.cpp`。UIは `TacticalYangrenStrategy.cpp` と既存の `TacticalGrandOrderInterface.cpp`。保存は現在版26。序章短縮・陽人の共通検証は `JourneyEpicCampaignTests.cpp`、実エンジンは `TacticalEpicCampaignQA.cpp`。[版25で導入した範囲](EPIC_CAMPAIGN_FLOW.md)。

広宗・陽人の11部隊の会戦は `NewGame/JourneyGrandBattle.hpp/.cpp`、対応する掛け合いは `JourneyGrandDrama.cpp`。保存版23で突破・本隊合流・味方の損耗を記録する。共通の検証は `tests/JourneyGrandBattleTests.cpp`、実エンジンの検証は `TacticalGrandBattleQA.cpp`。[実装範囲](GRAND_HISTORICAL_BATTLES.md)。

広宗の二つの方針と実費の強行軍は `JourneyGrandApproach.cpp`、新しい地形は `JourneyBattlefield.hpp` の `GuangzongFronts`。救援と生還に応じる会話は `JourneyGrandStrategyDrama.cpp`、次戦の配置は `JourneyPreparation.cpp`。UEの表示と入力は `TacticalGrandStrategy.cpp` / `TacticalGrandOrderInterface.cpp`。保存版24と共通検証 `JourneyGrandStrategyTests.cpp`。[具体的な挙動](GUANGZONG_STRATEGY.md)。

守備の反省から再挑戦の役を変える案は `JourneyDefenseAdvice.hpp/.cpp` と `JourneyDefenseRetryPlan.cpp`、４台詞は `JourneyDefenseRetryCouncil.cpp`。参考は歴史と分けて版12で保存する。[反省と役割の選び直し](DEFENSE_RETRY.md)。

攻めと守りを振り返る戦後の会話は `NewGame/JourneyDefenseAftermath.cpp`、人物の声は `JourneyDefenseVoices.cpp`。根拠の実守備記録は `JourneyDefense.cpp`、保存は版11。[実記録と帰陣の会話](DEFENSE_AFTERMATH.md)。

二つの烽火の現在条件と直前の実判定は `NewGame/JourneyDefense.cpp`。表示は `TacticalDefenseRead.cpp` と地図の札、実更新への返答は `TacticalDefenseResponse.cpp`。[行動消費と守備の結果](BEACON_DEFENSE.md)。

守備役にも攻めを託す比較は `NewGame/JourneySupportCombination.cpp`、実記録からの単発追撃は `JourneySupportFollowup.cpp`。二手を見届けた返答は `TacticalSupportComboResponse.cpp`。[連携と固守の代償](SUPPORT_COMBINATION.md)。

援護役の通常戦法を比べる読取は `NewGame/JourneySupportActions.cpp`、実際の予測と局所敵数は `JourneySupportActionPreview.cpp`。カードは `TacticalSupportActions.cpp`、守備隊との返答は `TacticalSupportResponse.cpp`。[一手と実結果の反応](SUPPORT_ACTIONS.md)。

自由な隊に北・南の援護先を示す読取は `NewGame/JourneySupport.cpp`、公開状況の変更確認は `JourneySupportContext.cpp`。UEの通常指揮への接続は `TacticalSupportChoices.cpp`、二択の表示は `TacticalSupportInterface.cpp`。[実行する行動・代償・対象範囲](SUPPORT_CHOICES.md)。

前戦で連鎖を担った武将が次の役を志願する案は `NewGame/JourneyContributionPlan.cpp`、軍議の４台詞は `JourneyContributionCouncil.cpp`。既存の `PlanExample` と採用操作を使い、通常の担当・行軍・支払いへつなぐ。[記憶から次の役目へ](COOPERATION_COUNCIL.md)。

河港の占領隊と成功した連鎖の参加者を戦後へ返す読取は `NewGame/JourneyContributionAftermath.cpp`、人物と役割ごとの声は `JourneyContributionVoices.cpp`。既存の `JourneyAftermathRole.cpp` へ接続し、同じ本幕と通常の結果表示を使う。[根拠と実戦確認](CONTRIBUTION_AFTERMATH.md)。

守備交代を戦後の本幕へ返す読取は `NewGame/JourneyAftermathRole.cpp`、前任・後任の声は `JourneyAftermathRoleVoices.cpp`。`JourneyCampaignDrama.cpp` / `JourneyEpisodeAftermath.cpp` が場面に接続し、`TacticalStoryPresentation.cpp` が通常の結果画面にも担当者を示す。[条件と確認](ROLE_AFTERMATH.md)。

車道の解消と守備交代の担当者は `TacticalMissionCredit.cpp`。実移動と進捗、既存の確定した交代記録を読み、`TacticalMissionCreditResponse.cpp` が名前付きの台詞を選ぶ。読取と実指揮の確認は `TacticalMissionCreditResponseTests.cpp` / `TacticalMissionCreditTests.cpp`。[担当者の反応と条件](MISSION_CREDIT.md)。

護送・烽火の節目の台詞は `TacticalMissionResponse.cpp`、指揮の前後と再生終了への接続・表示タイマーは `TacticalMissionMoments.cpp` / `TacticalPlayback.cpp`、肖像付き表示は `TacticalMissionMomentInterface.cpp`。純粋な読取の確認は `TacticalMissionResponseTests.cpp`、実指揮・保存・倍速との接続は `TacticalMissionMomentsTests.cpp`。[反応の節目・操作と制限](MISSION_MOMENTS.md)。

合戦の「今の狙い」は `TacticalMissionRead.cpp`。捕捉・味方・公開経路から案内を作り、上部の `TacticalBattleHeader.cpp` と簡単な采配へ渡す。「目標へ / U」のカメラは `TacticalMissionFocus.cpp`、実際の進行と表示・保存の検証は `TacticalMissionFocusTests.cpp`。[任務ごとの案内と保護](MISSION_GUIDANCE.md)。

軍議の本文・行間・枠・文字送りボタンは `TacticalCouncilSceneInterface.cpp`、前の台詞へ戻る入力は `TacticalEpisode.cpp`。3倍速は `JourneyRealtime.cpp` / `JourneySaveValidation.cpp` と `TacticalRealtime.cpp` / `TacticalPlayback.cpp`。演出中の速度ボタンは `TacticalCinematicInterface.cpp`。[操作と確認](COUNCIL_READING_AND_TEMPO.md)。

簡単な采配の「次の一手」は `NewGame/JourneyBattleChoices.hpp/.cpp`。捕捉に基づく単独・連携の候補を通常の予測で比較する。UEの読取・キャッシュ・即時発動は `TacticalBattleChoices.cpp`、肖像と代償を持つボタンは `TacticalBattleChoicesInterface.cpp`。共通の確認は `tests/JourneyBattleChoiceTests.cpp`、実際の発動と停止の確認は `TacticalBattleChoicesTests.cpp`。[操作・責務と制限](BATTLE_DECISIONS.md)、[面白さの調査](FUN_REDESIGN_RESEARCH.md)。

V10の兵・顔・髭・外套・軍旗の寸法は `TacticalInfantry.cpp` / `TacticalCompanyStyle.h`、部品のまとめ描画は `TacticalUnits.cpp`。8種の元モデルは `Unreal/Tools/make_battle_finish_v10.py`、質感・地面・光の取り込みは `prepare_battle_finish_v10.py`。[戦場の造形と質感](BATTLE_VISUAL_FINISH_V10.md)。

戦果に応じた武将の短い台詞・連鎖の音は `TacticalBattleResponse.cpp`、反応欄は `TacticalCinematicRelay.cpp`、鳴らす入口は `TacticalEffects.cpp`。元WAVの生成と取込は `make_tactic_response_audio.py` / `prepare_tactic_response_audio.py`。[策に応える一声](BATTLE_RESPONSE_UPGRADE.md)。

歩兵の前列・後列と武将の武器・部隊色は `TacticalCompanyStyle.cpp`、手と装備の接続は `TacticalInfantry.cpp`。元モデルと素材の再現は `Unreal/Tools/make_company_meshes.py` / `prepare_company_art.py`。[部隊の見た目と編集箇所](COMPANY_VISUAL_UPGRADE.md)。

剣の斬り・偃月刀の薙ぎ・蛇矛の踏み込みと、刃先から出す軌跡は `TacticalWeaponMotion.cpp`。命中の光の時刻と汎用の大円弧との切替は `TacticalEffects.cpp`。[動作と検証](WEAPON_MOTION_UPGRADE.md)。

隊長・刃・現在の相手への注目は `TacticalActionFocus.cpp`。`TacticalCinematicCamera.cpp`、`TacticalStandards.cpp`、`TacticalLabelLayout.cpp` が同じ注目情報を使い、カメラ・旗・名札を整える。[一手を見せる画面](ACTION_FOCUS_UPGRADE.md)。

戦場の高精細な地面は `TacticalGroundMesh.h`、移動範囲だけの更新は `TacticalGroundGrid.h`、河港の指揮所は `TacticalCommandPost.h`。実移動と損害の煙は `TacticalGroundAtmosphere.cpp`、新素材の再現は `Unreal/Tools/prepare_ground_atmosphere.py`。見せ場のカメラと戦果の配置は `TacticalCinematicCamera.cpp` / `TacticalCinematicInterface.cpp`。[最新の描画仕様](LANDSCAPE_VISUAL_REFINEMENT.md)。

本編の三戦の敵の役割は `NewGame/JourneyEnemyDoctrine.cpp`、共通の探索・競合と混乱への接続は `JourneyEnemyPlan.cpp`。自動指揮の到達可能な敵への集中と任務上の脅威の評価は `JourneyAutoEngagement.cpp`、橋頭の移動と味方同士の競合回避・接敵の迂回は `JourneyAutoPosition.cpp`。UEの推定表示は `TacticalEnemyPresentation.cpp`、実際の指揮と保存を使う確認は `TacticalEnemyDoctrineTests.cpp`。[仕様](ENEMY_BATTLE_PLANS.md)。

本編の地形・構え・挟撃の計算は `NewGame/TacticBattlefield.cpp`。`StrategistJourney` から呼ぶ戦法と通常攻撃が適用し、旧形式の戦法APIの標準値は保持する。敵の再配置は `StrategistJourneyAI.cpp` の `AdaptivePlans`。軍議を受けた掛け声は `JourneyCouncilStage.cpp` の `CouncilBattleVoice`、UEの接続は `TacticalPlayback.cpp`。[仕様と検証対象](BATTLEFIELD_TACTICS.md)。

通常の軍議の掛け合いは `NewGame/JourneyCouncilStage.cpp`。UEの読取は `TacticalCouncilRead.cpp`、話題・返答・送りは `TacticalCouncilScene.cpp`、画面は `TacticalCouncilSceneInterface.cpp`、三人の構図と登場・寄りは `TacticalEnsemble.cpp`。台詞ごとの表情指定は `JourneyEpisodeLine.warmMask` から `TacticalNovelArt.cpp` へ渡す。会話と実際の準備の接続・原画・残る範囲は [COUNCIL_PERFORMANCE.md](COUNCIL_PERFORMANCE.md)。

華やかな共通フレームは `TacticalChrome.cpp` / `TacticalStyle.h` / `TacticalWidgets.h`、簡単な采配と詳細の切替は `TacticalCommandsInterface.cpp`。軍議の数値の開閉は `TacticalNovelPlanInterface.cpp`。新背景は `Unreal/ArtSource/Novel/*-v2.png` と対応する `/Game/Art/Novel/T_*V2`。自動戦闘の観測に基づく判断は `NewGame/JourneyAutoBattle.cpp`、最大3手の戦法と実行順の比較は `JourneyAutoTactics.cpp`、UEの時計・通常戦法・手動復帰への接続は `TacticalAutoBattle.cpp` / `TacticalRealtime.cpp`。[仕様](HEROIC_UI_AND_AUTO_BATTLE.md)。

先遣の開始位置・初期士気・予備糧と一度の補給は `NewGame/JourneyPreparation.cpp`。準備の仕様は [PREPARATION_TRADEOFFS.md](PREPARATION_TRADEOFFS.md)。

作戦の費用差・不足・実際の士気・武将の助言は `TacticalPreparationRead.cpp`。改善の経緯と次の候補は [IMPROVEMENT_LOG.md](IMPROVEMENT_LOG.md)。

会話から作戦書・出陣への接続は `TacticalNovelPlan.cpp` / `TacticalNovelPlanInterface.cpp`。[仕様](NOVEL_OPERATION_FLOW.md)。

会話のノベル表示と共通の意匠は `Unreal/Source/GunyuTactics/TacticalNovel*.cpp` と `TacticalStyle.h`。[仕様と原画の入口](NOVEL_VISUAL_UPGRADE.md)。

大河ドラマを意識した序章の本幕は `NewGame/JourneyEpisode*.cpp`、全画面の閲覧と入力は `Unreal/Source/GunyuTactics/TacticalEpisode*.cpp`。担当と実装範囲は [EPISODE_DRAMA_UPGRADE.md](EPISODE_DRAMA_UPGRADE.md)。

2026-10-21以降の開発先はUnreal Engine。エディタで開く入口は `Unreal/GunyuTactics.uproject`。`Unreal/Source/GunyuTactics/` の `TacticalOrders.cpp` が既存の `StrategistJourney` へ命令を渡し、`TacticalField.cpp` が仮の3D地形・部隊を描く。`TacticalPresentation.cpp` は観測情報と成立予測を表示へ変換、`TacticalInterface.cpp` は武将カード・命令・連鎖編集、`TacticalController.cpp` はカメラ・入力、`TacticalSmoke.cpp` は結合検証を担当。素材とライトはUEエディタから編集できる。詳しくは [Unreal/README.md](Unreal/README.md)。以下は共通ルールと旧Siv3D画面の案内。

まず Main.cpp → NewGame/CampaignScene.cpp → NewGame/CampaignTurn.cpp の順に読むと、起動・画面・ゲームルールのつながりが分かる。

UEの行動演出は `TacticalPlayback.cpp`（実結果を順に表示）、`TacticalUnits.cpp`（隊列・旗・糧車・衝撃・音）、`TacticalPlaybackTests.cpp`（結果の不変性とスキップ）に分けている。武将肖像は旧版と同じ `PortraitCatalog.hpp` の対応を利用する。ゲームのフルスクリーン起動は `Unreal/Play.cmd`、編集は `.uproject` が入口。

UEの会話・軍議・戦後は `TacticalJourney.cpp`、その画面は `TacticalJourneyInterface.cpp`。`TacticalJourneyTests.cpp` は同じ公開命令で出会い・募兵・敗北と再挑戦・３戦・終幕を通す。準備に必要な資源は共通ルールの `StrategistJourney::PreparationCosts` と `CanPrepare` から読み、表示だけの費用と実際の支払いを別々に定義しない。

`TacticalConversations.cpp` は作戦・護送・損耗・撤収に応じた３人の反応、`TacticalPromiseTests.cpp` は約束を選んだ護送と撤収・再挑戦・次戦の人物の検証。共通ルールの `StrategistJourneyObjectives.cpp` が `SelectPromise` と `Withdraw` を処理し、実績は `StrategistJourney::history` に記録する。人物との会話を繰り返すだけで実績や絆を加算しない。参照原稿と複数の課題を一緒に解決する狙いは [STORY_STRATEGY_IMPROVEMENTS.md](STORY_STRATEGY_IMPROVEMENTS.md)。

ヘッダー（.hpp）は主に「持っているデータと、呼べる関数」。実際の処理は同名や役割名の.cppにある。同じクラスの関数を複数の.cppに分けているため、別ファイルでも同じゲーム状態を扱う。ファイルを分けるために別のシステムへ作り直したわけではない。

戦法の予約不可理由と対象更新は `Unreal/Source/GunyuTactics/TacticalTacticAvailability.cpp`、その回帰確認は `TacticalTacticAvailabilityTests.cpp`。[仕様](TACTIC_AVAILABILITY_FIX.md)。

戦い方と主人公への評価は `NewGame/JourneyBattleStory.cpp`、台詞は `JourneyDrama.cpp` / `JourneyCouncilDrama.cpp`。UEの掛け合い表示は `TacticalStoryPresentation.cpp` / `TacticalDialogueInterface.cpp`。[仕様](BATTLE_STORY_UPGRADE.md)。

## 最初に読む5ファイル

新しい本編序章の入口は `CampaignSceneInput.cpp` → `StrategistJourneyScene.cpp` → `StrategistJourney.cpp`。従来の全国戦略は以下の５ファイルを参照する。

| ファイル | 分かること |
|---|---|
| Main.cpp | 起動設定、フォント登録、更新と描画を毎フレーム呼ぶ場所 |
| NewGame/CampaignScene.cpp | 自由戦略の画面全体と英雄譚への切替 |
| NewGame/CampaignTypes.hpp | 都市・武将・部隊・任務が持つ数値 |
| NewGame/Campaign.hpp | 自由戦略で呼べる命令と、ゲームが保持する状態 |
| NewGame/CampaignTurn.cpp | 1日を進めるとき、何をどの順で処理するか |

## 本編序章と連鎖戦闘

| ファイル | 担当 |
|---|---|
| StrategistJourney.hpp / .cpp | 主人公の進行、出会い・軍議・準備・３戦・戦後、同じCampaignの資源と信頼 |
| StrategistJourneyAI.cpp | 観測に基づく敵の移動、伏兵と通常交戦、指揮区切り |
| JourneyMission.hpp | 突破・護送・防衛の任務データ、期限、配置と目的地 |
| StrategistJourneyObjectives.cpp | 固守、糧車の進行、二拠点の維持、目的ごとの勝敗 |
| TacticChain.hpp / .cpp | 戦法の状態、単独発動、成功順の100/125/150％、途中停止、観測コピーでの予測 |
| TacticCatalog.cpp | 得意・共通・固有戦法の担当、説明、士気費用 |
| TacticChainActions.cpp | 各戦法の成立条件、効果、支払い、１戦１回、段階ごとの変化記録 |
| JourneyEnemyPlan.hpp / .cpp | 観測盤面からの敵の進軍・護送車への接近・固守・混乱、推定攻撃圏 |
| StrategistJourneyScene.hpp / .cpp | 会話と軍議の操作、移動と戦法の予約、ズーム、カットインの順次再生 |
| StrategistJourneySceneDraw.cpp | 会話、野営地、HEX戦場、予約の成立見込み、戦後の表示 |
| tests/TacticChainTests.cpp | 成立と対抗、情報漏れ、資源と人物関係の引き継ぎ |
| tests/JourneyMissionTests.cpp / JourneyPlaythroughTests.cpp | 任務ごとの進行と精算、通常操作による３戦完遂と異なる防衛手順 |

仕様・操作・未実装範囲は [CHAIN_BATTLE.md](CHAIN_BATTLE.md)。連鎖のルールはSiv3Dに依存しないため、画面を立ち上げず検証できる。全国戦略の保存形式へ局地戦を混ぜず、今の序章はメモリ内で進行を保持する。

## 自由戦略のルール

軍師戦役の仕様と実装は [STRATEGIST_SPEC.md](STRATEGIST_SPEC.md) が入口。`StrategistBattle.cpp` が戦場と目的、`StrategistWarScene.cpp` が軍議・命令・時間の入力、`StrategistWarSceneDraw.cpp` が表示を担当する。補給・戦闘・移動は既存の `Campaign::AdvanceBattleDay()` を利用する。

`BattleIntelligence.cpp` は各軍が見た情報、`StrategistBattleIntelligence.cpp` はその情報を使う敵判断・経路・報告、`StrategistBattleOperations.cpp` は条件付き作戦の評価と合図を扱う。作戦編集の入力と画面は `StrategistWarSceneOperations.cpp`。現実の戦場の状態はCampaign、知っている情報はBattleIntelligenceへ分け、表示に未発見の敵の実状態を渡さない。

| ファイル | 担当 |
|---|---|
| Campaign.cpp | 初期配置、名称、座標、記録、旧形式の地図の初期化 |
| CampaignEconomy.cpp | 内政、募兵、事業の完了、月末収入、勝敗判定 |
| CampaignLogistics.cpp | 兵糧輸送の出発条件、積荷の支払い、到着日数の見積もり |
| CampaignAssignments.cpp | 武将の都市間異動、移動日数、到着と陥落時の中止 |
| CampaignOfficers.cpp | 武将の空き状況、親密度、役割による部隊連携 |
| CampaignDiplomacy.cpp | 停戦、使者、謀略、任務の結果 |
| CampaignOrders.cpp | 出陣、進路探索、撤退、移動、帰還 |
| CampaignSupply.cpp | 補給できる領地の探索、兵糧消費、糧切れ |
| CampaignCombat.cpp | 戦法を予約できる条件、包囲する方向数 |
| CampaignDailyCombat.cpp | 戦法の発動、野戦・攻城の損害、都市の陥落 |
| CampaignAI.cpp | AIの命令期の判断 |
| CampaignTurn.cpp | 上記を1日単位で順に呼ぶ入口 |
| CampaignSave.cpp / CampaignLoad.cpp | JSONへの保存 / 読込と不正な値の検証 |
| WorldLayout.hpp / MapCamera.hpp | 地形・都市の配置 / 拡縮と画面座標の変換 |

この表のファイルはすべて NewGame/ 内にある。

## 自由戦略の画面

| ファイル | 担当 |
|---|---|
| CampaignScene.cpp | 全体の描画を呼び出す |
| CampaignSceneInput.cpp | スタート、保存、時間進行、選択、出陣などの入力 |
| CampaignSceneCamera.cpp | 地図の拡縮、移動、マウス位置からマスを選ぶ |
| CampaignSceneLayout.cpp | ボタンを置く位置 |
| CampaignSceneMap.cpp | 地形、都市、部隊、進路、ミニマップの描画 |
| CampaignScenePanel.cpp | 左側の都市・部隊の情報と命令ボタン |
| CampaignSceneMenu.cpp | スタート画面 |
| CampaignSceneLogistics.cpp | 輸送先・積荷・到着目安と輸送命令 |
| CampaignSceneAssignments.cpp | 武将の送り先・到着日・異動中の表示 |
| CampaignSceneCouncil.cpp | 武将評定・親密度・任務と、群雄の記録 |
| CampaignScenePreview.cpp | 開発用の画面プレビュー |
| CampaignUI.cpp | 共通のボタンと勢力の色 |

たとえば「兵糧の減り方」を変えるなら CampaignSupply.cpp。「兵糧の見せ方」を変えるなら CampaignScenePanel.cpp を見る。

## 英雄譚のルール

| ファイル | 担当 |
|---|---|
| HeroStory.hpp / HeroStory.cpp | 英雄譚の状態、座標や章の基本情報、記録 |
| HeroStoryProgression.cpp | 会話の選択、任務の配置、内政・訪問、勝利・失敗・再挑戦 |
| HeroStoryRelationships.cpp | 親密度、準備担当、役割連携 |
| HeroStoryBattle.cpp | 移動、通常攻撃、敵と民の手番、戦闘終了条件 |
| HeroStorySkills.cpp | 英雄の戦法、闘志、絆の号令、戦場での決断 |
| StoryBook.hpp | 章のタイトル、会話、選択肢、史話 |
| StorySave.cpp / StoryLoad.cpp | 英雄譚の保存 / 読込 |
| OfficerCore.hpp / OfficerTraits.hpp | 両モード共通の役割・連携 / 自由戦略の個性・戦法の定義 |

## 英雄譚の画面と演出

| ファイル | 担当 |
|---|---|
| HeroStoryScene.cpp | 開く・戻る・保存、ボタンの位置などの共通処理 |
| HeroStorySceneInput.cpp | 選択、移動、攻撃、戦法などの入力 |
| HeroStorySceneDraw.cpp | 現在の状態に応じ、以下の画面を呼び分ける |
| HeroStorySceneMenu.cpp | 英雄譚の入口 |
| HeroStorySceneDialogue.cpp | 会話、準備、結末、失敗時の表示 |
| HeroStorySceneCivil.cpp | 内政と訪問の画面 |
| HeroStorySceneBattle.cpp | 戦場の命令と情報、戦場での選択イベント |
| HeroStorySceneNotes.cpp | 史話、人物、選択の記録、仲間同士の関係 |
| HeroStoryScenePreview.cpp | 開発用プレビュー |
| StoryPresentation.cpp | 損害表示と武将の活躍演出を始める |
| StoryPresentationDraw.cpp | 背景・人物・戦場・演出の描画 |
| StoryPresentationAudio.cpp | 音の生成、再生、停止、音量切替 |

## 更新と描画の違い

入力・シミュレーションの関数がゲーム状態を変える。draw系の関数は、その状態を画面に表示する。戦闘ルールを直すときは Battle / Combat、画面を直すときは Scene / Presentation を探す。

1日の処理順は CampaignTurn.cpp が決める。同日の損害を一括計算してから移動する順番は、戦闘結果に関わるため維持する。

## 編集後の確認

Sangokushi.slnには分割した.cppを登録済み。Visual Studioのソリューションエクスプローラーでは「Source Files → 自由戦略／英雄譚 → ルール・画面・保存・演出」に分類している。対応するヘッダーも同じ分類で探せる。NewGame/でファイル名がCampaignで始まるものが自由戦略、HeroStoryまたはStoryで始まるものが英雄譚。

tests/run.ps1はシミュレーションの.cppをライブラリへまとめ、実際の実装を使って戦闘・補給・内政・物語・保存を検証する。新しい.cppを増やす場合は、Visual Studioのビルド対象と、このスクリプトの対象リストへ追加する。

.clang-formatと.editorconfigでタブ幅4・UTF-8 BOM・改行などの書式を揃えている。セーブ形式、ゲーム内の文章、数値、ルールは今回の整理で変更していない。

ファイル分割時にはDebug・Releaseビルド、既存テスト、5画面の起動で確認済み。分割前の実装と同条件で自由戦略180日・英雄譚全6章を進め、途中の保存データが一致することも確認した。

新しい戦闘の判断は CampaignBattleRules.cpp（構え・射程・射線）、HeroStoryObjectives.cpp（章の約束・拠点・守備）を入口に読む。両方の射線判定は BattleCore.hpp の ClearRay を使う。

CampaignReturn.cpp は指定した味方都市への帰還・即時入城、CampaignSceneArmyOrders.cpp は帰還先選択と帰還ボタンの入力を扱う。

## 敵AIを読む順番

- CampaignAI.cpp：命令の回数管理と実行。10日ごとに城数に応じた命令を回復・同日の再実行防止。
- CampaignAIPlanning.cpp：危機、兵糧、武将、到達できる目標を評価し、優先順位つきの候補を作る。
- CampaignAIArmies.cpp：日々の撤退、近くの城の救援、輸送隊護衛、攻撃対象、戦法の発動判断。
- HeroStoryAI.cpp：地形・占有・射線・損害・守備から、敵の攻撃対象と移動先を選ぶ。
- tests/AITests.cpp：状況別の判断と、3勢力の長期シミュレーション。

命令を1つ実行するたびに候補を作り直す。武将や都市資源が使用済みになるため、実行前の候補を続けて流用しない。判断の理由は群雄の記録へ残す。

- `NewGame/CampaignAIOperations.cpp`：敵軍の攻城隊と支援隊の足並み、集結待機の期限、攻勢中止。日次移動の停止情報を返し、戦闘停止とは別に判断する。

- `NewGame/CampaignBattlefield.cpp`：敵部隊の補給封鎖範囲、味方護衛と守備兵による保護、方向数に基づく包囲圧力。補給・輸送経路・戦闘・AI・画面が同じ評価関数を使う。

- `NewGame/CampaignTerrainDraw.cpp`：軍略地図の地面・山並み・森林・水面・橋。地面と水面は地図テクスチャにキャッシュし、山・森の素材は `CampaignSceneTerrain.cpp` から直接描画する。
- `NewGame/CampaignMarkerDraw.cpp`：城郭、部隊の軍旗と兵力バー、既存の英雄肖像と未収録武将の紋章。
- `NewGame/CampaignVisuals.hpp`：本編の地図・部隊欄が使う描画関数。ゲームのルールやセーブには依存する状態を追加しない。

- `NewGame/HexGrid.hpp`：本編のHEX座標、六方向隣接、距離、射線。旧セーブは `Campaign::hexMap=false` で従来の四角地図を使う。
- `SANGOKUSHI14_REBUILD.md`：全面刷新の実装状況と未実装の主要項目。旧コアより現在のユーザー指定を優先する。

- `NewGame/CampaignRegions.cpp`：府・地域の生成、占領、支配拡大、都市への追加収入。
- `NewGame/CampaignSceneRegions.cpp`：府の地図表示、選択区画、地域情報パネル。

- `NewGame/CampaignLandscapeDraw.cpp`：六角マスの共有辺、川岸・海岸、畑、地図の照明、交戦エフェクト。地形の描画を入力・進行処理と分ける。

- `NewGame/CampaignMapArt.hpp/.cpp`：MapArt画像の読み込み、山・森・都市・府の画像配置、地形マスへの材質UV、画像欠落時の代替。画像本体と生成プロンプトは `App/MapArt/`。

武将の追加データは `NewGame/CampaignRoster.cpp`。既存ID 0〜23を維持し、24〜71を追加します。兵科・地形・戦法の補正は `CampaignBattleRules.cpp` の `OfficerAttackPercent` / `OfficerDamagePercent` に集約し、戦闘計算と情報パネルで共有します。人望の士気支援と不屈の士気軽減は `CampaignDailyCombat.cpp`。

武将肖像の対応表は `PortraitCatalog.hpp`、描画は `CampaignPortraitDraw.cpp`。戦法の成功イベントは `CampaignDailyCombat.cpp` が `tacticEvents` に発行し、次の日の処理でクリアします。演出は `CampaignPresentation.cpp`（順番と時間）、`CampaignPresentationDraw.cpp`（カットイン・戦場効果）、`CampaignPresentationAudio.cpp`（外部素材なしの効果音合成）に分割。演出はゲーム状態を書き換えず、UIが日数進行を待ちます。

情報メニュー：`CampaignInformation.hpp` が閲覧用の一覧、絞り込み、並べ替え、任務状況、親密度、勢力集計を提供します。64bitで資源を集計し、ゲーム状態は変更しません。UIは `CampaignSceneInformation.cpp`（入力・選択・地図への移動）、`CampaignSceneInformationDraw.cpp`（一覧）、`CampaignSceneInformationDetail.cpp`（詳細）、`CampaignInfoLayout.hpp`（共通の座標）に分割しています。`tests/InformationTests.cpp` で一覧と集計を検証します。

## 城の特色と太守

城情報の「都市運営・太守の任命」から、待機中の所属武将を太守へ任命できる。任命は金100・命令1、解任は命令1。太守は他の任務に使用できず、置き換えると前任者は通常任務へ戻る。命令期間のみ実行でき、閲覧中は日数を停止する。

新マップの30都市は穀倉（都市兵糧収入+40%）、商都（金収入+40%）、軍都（募兵+500）、要塞（守備兵被害-15%）、兵站拠点（実効兵站+20）の5種類。分類はゲーム用の設定。旧レイアウトは一般都市。太守の政治で収入、統率で防衛、兵站適性で実効兵站、内政担当との親密度で開発量が変わる。携行糧は都市の実在する蓄えから差し引く。府収入には都市収入補正を重ねない。陥落時は太守を解任し、既存の武将避難処理を使用する。

`CityIdentity.hpp` に特色の定義、`CampaignGovernance.cpp` に任命・効果計算、`CampaignSceneGovernance.cpp` に候補比較と任命画面を分離。敵AIも命令予算を使い、指揮官を残して政治に優れた候補を任命。セーブ形式13は太守を保存し、形式12以前は空席として読み込む。`GovernanceTests.cpp` と保存テストで兼務禁止・資源保存・収入・補給・攻城・避難・旧データ互換性を確認する。

## 英雄譚の映像・会話演出

6章は `App/StoryArt/chapter-scenes-v1.png` の3列2行アトラスから別々の情景を表示する。オリジナルの物語イラストであり、史料の図版ではない。生成方法と全文プロンプトは `App/StoryArt/CHAPTER_ART_PROMPT.md` に記載。章開幕は全画面で3.6秒表示、クリック・Space・Enterで省略可能。

各章の導入・準備・勝利後に2つずつ創作会話を加え（36場面）、既存の決断会話を3ページ目に表示する。クリックまたはSpace・Enterは、表示途中なら全文表示、全文表示後なら次の会話へ進む。2つの決断は3ページ目で選択する。会話の表示位置・途中ページは保存対象外なので再開時は当該段階の会話から読み直せる。既存の決断・資源・任務・成果の保存形式は維持する。

`StoryDrama.hpp` は創作会話、`HeroStorySceneCinema.cpp` は章開幕・会話の送り、`HeroStorySceneDialogue.cpp` は映画調の会話・成果を振り返るエンディングを担当。歴史の背景は既存の史話で確認できる。ストーリーの拠点確保・救出・勝利・敗北・第一部完了でカットインを表示する。戦法演出はSpace・Enterで省略。ストーリー武将の顔は本編と同じ武将アトラスを使い、NPCの会話枠は情景イラストを使う。

本編の戦法はカットイン・速度線・衝撃波・火花を強化。戦法効果や日数の計算は変更せず、演出中は既存の進行停止を維持する。プレビュー名は `story-intro`、`story-cinema`、`story-spectacle`、既存の `story-prepare`、`story-ending`、`tactic-cutin`。

## 戦場の動きと戦況に応じた武将の反応

Gキーで追加の戦場演出を切り替える。交戦の火花・砂煙・弓兵の矢の軌跡、攻城中の火煙と投射物、進軍の土煙を表示する。交戦時は合成した太鼓・金属音の環境音を流す。Mキーの効果音設定は追加音にも適用し、情報画面や戦法カットイン中は環境音を止める。

城の所有者変更、実際の敗走、補給路の途絶・復旧、大きな損耗から、顔付きの戦況速報・創作の台詞を表示。普通の反応は武将ごとに10日間抑制し、待機報告は最大6件。城の速報を優先する。演出・台詞は保存しない。帰還・入城を敗走と誤認せず、占領後の守備兵移管を損耗の台詞として扱わない。戦争の計算には介入しない。

`BattlefieldMoments.hpp` は小さな観測データとイベント判定、`CampaignSpectacle.cpp` は時間・台詞・音、`CampaignSpectacleDraw.cpp` は地図効果と速報を担当。新しい観測の回帰テストは `BattlefieldMomentsTests.cpp`。プレビューは `battle-immersion` と `city-drama`。ストーリーの長坂に雨、赤壁に火の粉、桃園に花びらを追加し、会話・章開幕の前景に表示する。

## 攻城の状況表示と戦況速報からの移動

攻城配置中の都市は、守備兵・攻撃側の部隊数と兵力・攻城隊数・最大包囲方向数・攻城補正・補給途絶を地図上に表示する。城の周囲の線は、敵のいる方向を示す。同じ勢力の包囲方向数から最大の補正を計算し、別々の勢力の包囲数を足さない。戦闘部隊は隣接してその城を目標としている場合だけ攻城配置に数え、輸送隊・帰還中・停戦相手は除く。敵部隊との交戦が優先される場合もあるため、与ダメージ予測ではなく現在の配置として表示する。

戦況速報をクリックすると、その現場へカメラを移し城や部隊を選択する。×は次の速報へ進める。マウスを重ねている間は速報の表示時間を保持する（日数進行は変更しない）。速報の上で地図のクリック・ズーム・ドラッグを誤って操作しないよう入力を区別する。`SiegeStatus.hpp` は集計、`CampaignSceneSieges.cpp` は表示を担当し、`BattlefieldMomentsTests.cpp` で同方向の重複・輸送・帰還・停戦と実際の包囲補正を確認する。プレビュー名は `siege-overview`。

## 部隊連携の確認

部隊を選択してLキー、または右の部隊パネルの「連携を見る L」をクリックすると部隊連携画面を開く。閲覧中は日数進行を停止し、閉じると元の進行状態に戻る。同じ勢力の出陣部隊の名前をクリックすると、その部隊が受ける効果へ切り替える。「地図で見る」は選択部隊の位置へ移動する。

地図では選択部隊が受けている連携を色付きの線と輪で表示する。橙は攻撃、青は防御、緑は糧消費、金は士気。複数の効果がある場合は代表色。詳細画面は親密度・距離・現在の補正と、発動しない理由（距離、親密、帰還、士気、兵糧、輸送隊、役割）を表示する。同じ効果の補正は最大値のみ。離れた部隊の「見込」は役割と親密度に基づく潜在効果で、移動や他の条件を満たす必要がある。

`Campaign::FormationLink` で1対1の連携判定を共有し、戦闘の合計 `Formation` と画面の集計が同じ結果を使う。既存の連携計算の条件・補正量は維持する。`FormationStatus.hpp` は仲間と発動条件、`CampaignSceneFormation.cpp` は画面・地図の線を担当。`FormationTests.cpp` で総効果・同役割・距離・士気・兵糧・帰還・輸送・親密の一致を確認する。プレビューは `formation-info` と `formation-map`。

## 共同訓練で関係を育てる

城情報の「都市運営・共同訓練」→都市運営画面の「共同訓練 / 親密度」から開始。同じ城に所属する待機中の武将2人が必要。金300・糧500・命令1を支払い、10日後に親密度+12（上限100）。都市ごとに同時に1組。親密段階40・60・80を超えると連携段階が上がる。戦場での効果は相手の役割と配置・士気・補給にも依存し、親密度は共同内政・使者の協力にも使う。

訓練中は2人とも出陣・内政・使者・異動・太守の任命に使用できない。中止は追加命令を使わず、返金・親密度の成果なし。城が陥落すると即座に中断し、既存の避難処理へ戻す。敵AIは30〜59日の安全な後方で、余剰人材がいる時に親密40未満の組を育てる。

`CampaignTraining.cpp` に開始・中止・日次進行・中断を分離し、`CampaignSceneTraining.cpp` が2人の選択と成果予告・残り日数を表示。形式14で訓練を保存し、形式13以前は訓練なしで読み込む。情報メニューも共同訓練の担当と残り日数を表示する。`TrainingTests.cpp` と保存テストでコスト・兼務禁止・10日完了・上限・中止・陥落・継続保存を確認。プレビューは `joint-training`、`training-progress`、`training-compact`。

## 音楽
`MusicPlayer.hpp/.cpp` は両モードのBGMストリーミング、クロスフェード、カットイン時の減音、B/Nキーと画面ボタンを担当します。`MusicCues.hpp` はゲーム状態から曲を選ぶ純粋な関数で、`tests/MusicCueTests.cpp` が平時・交戦・敗北・勝利・ストーリー各段階の選曲を検証します。既存の効果音プレイヤーとは分離しています。

音源は `App/Music`、作曲・合成スクリプトは `tools/build_story_music.py`（Python + NumPy）。同梱READMEに曲と生成方法を記載。`StoryBattleSpectacle.cpp` はストーリーの戦法後半のマップ上の演出、`HeroStorySceneCinema.cpp` は章開幕と仲間の肖像を担当します。

### 英雄譚の戦場描画
`StoryBattleTerrain.cpp` は地形・拠点・船、`StoryBattleUnits.cpp` は隊列・旗・肖像と移動・攻撃の軌跡、`StoryBattleSpectacle.cpp` は戦法・火攻めの効果を担当します。`StoryPresentation::Capture` は前後の実際の状態から移動と損害を抽出し、操作側が渡す武将番号を攻撃の起点に使います。敵手番全体の集計から攻撃者を推測せず、対象への被弾演出で表示します。状態とセーブは変更しません。

`HeroStorySceneBattle.cpp` はカーソル下の敵の予定を可視化し、通常攻撃の結果を状態コピーで予測します。プレビュー `story-strike` / `story-firestorm` は弓と火攻めの効果の確認に使えます。

`CampaignSceneTerritory.cpp` は領土の凡例とその画面領域を担当。勢力の共通色は `CampaignUI.cpp`、領土の塗りと境界はキャッシュされる `CampaignSceneMap.cpp` にあります。補給表示時は領土の塗りを抑えて補給色も読み取れるようにしています。

## 内政画面と命令の規模
`CampaignSceneDomestic.cpp` は仕事選択・担当武将の比較・開始可否・進捗表示を担当します。`CampaignSceneCouncil.cpp` の画面7として表示し、太守・共同訓練画面にもつながります。仕事の計算と決済は既存の `Develop` / `CityWorkGain` / `CancelWork` を使います。

`Campaign::CommandLimit(faction)` は全シナリオの都市所有者から命令容量を算出。`commandBudget` は現在の命令期間の容量で、`FinishDay` の10日境界で容量と残数を更新します。AIは期間の初回計画で同じ容量を設定し、同日再計画やロードで予算を増やしません。形式15は `commandBudget` を保存し、旧形式では残数を維持します。`tests/CommandBudgetTests.cpp` は0～30城・命令期間更新・城喪失・AI再計画・旧盤面を検証し、`SaveDataTests.cpp` は予算の往復・不正残数・旧形式を検証します。

## 都市発展と国策
`CityGrowth.hpp` は規模名と必要能力、`PolicyDefinition.hpp` は国策名と負担を定義。`CampaignDevelopment.cpp` は日次昇格・募集上限・政策枠・登用と撤回・適性と在席の判定を担当します。`CampaignGovernance.cpp` / `CampaignEconomy.cpp` が収入・兵站・募兵・防衛・内政開発・月末治安に効果を反映します。国策を担当していても `Busy` に追加せず、内政・太守と兼務可。出陣・移動・外交中は効果を休止します。

`CampaignScenePolicies.cpp` は国策の選択・候補・効果・負担、`CampaignSceneDomestic.cpp` は規模と次の条件を表示します。形式16で都市level・武将policy・9人分のpolicyCouncilを保存。読み込みは範囲・人数・所属勢力・同一武将/政策の重複を検証します。`DevelopmentTests.cpp` と保存テストが条件・永続成長・休止・費用・個性/得意・旧形式を検証。プレビューは `city-growth`、`national-policy`、`policy-compact`、`metropolis-map`。

### 自然地形の表示
`CampaignMapArt.cpp` は世界座標の連続UV・気候の色調・新しい山/森林の素材を担当。`CampaignSceneTerrain.cpp` が表示範囲の山・森と隣接数を取得し、元画像の縦横比を維持して画面へ直接描画します。主稜線と支稜線の大きさは隣接数で変わります。領土境界は素材の上に描きます。城・府は別の既存素材を使用。地面・水面の地図キャッシュは48px/マスで、領土表示フラグの変更時にも再描画します。`CampaignSceneTerritory.cpp` がTキーの表示モードのボタン、`CampaignSceneInput.cpp` が入力を処理します。初期モードは領土色、強い勢力色は領土色モードで使用します。

新素材は `App/MapArt/terrain-relief-v2.png`、生成プロンプトは `App/MapArt/TERRAIN_V2_PROMPT.md`。画像欠落時は旧素材または手続き描画へ戻ります。`metropolis-map`、`world`、`territory-world` で拡大・自然地形・領土色を確認できます。


`CampaignSceneTerrain.cpp::drawTerrainTransitions` は森林・山の近傍分布を共有頂点で補間し、地面キャッシュへ林縁・山麓の色を描きます。`drawTerrainRelief` は画面内の素材・森林の隙間と林縁・内陸の勢力境界を描画。`CampaignLandscapeDraw.cpp::Shore` は共有端点を固定した水際の曲線と砂浜・浅瀬を担当します。海との境界は太い勢力線を省略し、地形ルールには影響しません。


`CampaignSceneScenery.cpp` は都市周辺と水面の景観を担当。`drawCityLandscape` は平野に小道・農地・集落を配置し、農業値と都市規模から農地の密度と家の数を決めます。地図更新時にキャッシュへ描画。`drawWaterSurface` は表示範囲の川・海だけに時間依存の光の筋を描き、橋には重ねません。遠景では筋を減らし、1マス12px未満では省略します。小道は景観であり、経路・移動速度・補給の計算を変更しません。


## 本編UIの構成
三國志14の公式メイン画面の役割分担を参考に、地図を中心に再配置。市販ゲームのUI画像は使わず、描画コードと既存の独自素材で構成しています。

- `CampaignSceneHUD.cpp`：上部の君主・経過年月旬・命令書・勢力資源・進行操作、下部の勢力コマンド、作戦/報告欄、設定ポップアップ。年表示は開始からの経過年で史実年ではありません。
- `CampaignScenePanel.cpp` / `CampaignSceneRegions.cpp` / `CampaignSceneLogistics.cpp`：左側の選択対象と命令。都市の内政値はゲージで表示。
- `CampaignSceneLayout.cpp`：コマンドの共通座標。保存・読込・勢力選択のボタンは設定を開いた時だけ有効。
- `CampaignSceneCamera.cpp`：右下ミニマップ、地図UIの当たり判定、全図/拡縮/移動。
- `CampaignUI.cpp::Panel` / `DrawButton`：紺のグラデーションと銀・金の罫線を使う共通意匠。情報・内政・施政・任免と勢力選択にも適用。

設定を開くと進行を停止し、閉じると元の進行に戻ります。Escで選択対象を解除。補給は下部のボタン/Tab、領土色は右下のTボタン。初期表示は領土色（地形を残す薄い塗り）。プレビュー `ui-settings` と `ui-compact` を追加しています。


## 中国全土の全国図
`CampaignSceneAtlas.cpp` は全国図の表示・都市紋章・地名の重なり回避・部隊の実際の進路を担当。`ChinaAtlas.hpp` は既存30都市の表示用アンカーと、戦場マスから全国図への滑らかな投影を担当します。都市ID・論理地形・セーブ形式は変更しません。全国図の勢力色は都市の支配勢力をもとにした概況であり、個々のHEXの占領/補給状態は戦場図で表示します。勢力色画像は都市所有者が変化した時だけ作り直し、海は元画像の色から除外します。

背景は `App/MapArt/china-atlas-v1.png`、内蔵image_genで作った独自の地形画。ユーザーの参考画像は雰囲気の参考に使用し、ゲーム画面の素材を転用していません。生成プロンプトは `App/MapArt/CHINA_ATLAS_PROMPT.md`。位置は表示上の概略で、測量データや史実シナリオではありません。

新規開始/読込はHEX戦場図。全国図はFで任意に開きます。F/下部ボタンで戦場図と切替、出陣と補給表示は戦場図へ移ります。全国図でも都市選択と命令が可能。都市が密集する場所は最寄りの紋章を選択します。`ChinaAtlasTests.cpp` が都市アンカーと全マスの投影の有限性・範囲・隣接の連続性を確認。プレビューは `china-atlas`、`china-atlas-city`、`china-atlas-compact`、`china-atlas-route`。


## HEXグリッドを維持した戦場の描画
通常表示を戦場図に戻し、六角グリッドを初期ONに変更。`CampaignSceneTerrain.cpp::drawHexGrid` は `tileCenter` と `TileShape` を使い、実際の選択・経路と同じ座標で山・森の上に境界線を描画します。表示範囲だけ描画し、H/下部「マス」で切替。参考画像の都市紋章と金色の名前は `CampaignLandscapeDraw.cpp::CityBanner` に反映。名札の描画・クリック領域は `CityBannerRect` を共有し、都市名からも選択できます。詳細マップの所有色は実際のHEXの所有者を使います。


## 褐色の中国マップを維持したグリッド表示
ユーザーの指示を修正し、褐色の全国図の背景・都市位置・勢力色を維持して、その上へ整った六角グリッドを重ねます。新規開始・読込はこの全国図を表示。`CampaignSceneAtlas.cpp::ensureAtlasGrid` が透過RenderTextureへ線をキャッシュし、`BlendState::MaxAlpha` でアルファを書き込みます（既定の2Dブレンドでは透明な描画先のアルファが増えません）。H/「マス」で切替。全国図のグリッドは表示の補助で、既存の96×64論理HEXの地形・移動判定を変更しません。既存の都市選択・部隊進路表示も維持します。


## 全国図のズーム・移動
`AtlasCamera.hpp` は正規化座標でカメラ中心と倍率を保持。ホイールのカーソル位置を維持した1〜6倍のズーム、中ドラッグ・矢印キーの移動、端のクランプ、全図リセットを担当します。`CampaignSceneAtlas.cpp` の `atlasViewport` は固定表示枠、`atlasRect` はカメラから計算する画像の描画範囲です。地形・勢力色・グリッド・都市・部隊・進路・クリック/ホバーが共通の変換を使い、枠外はシザーで切り取ります。グリッドのキャッシュ生成時のみシザーを無効にし、全画像の線を保存。`ChinaAtlasTests.cpp` でカーソル固定・最大最小倍率・移動境界・リセットを検証します。プレビュー `china-atlas-zoom` / `china-atlas-zoom-compact` は倍率3の経路表示です。

## UEの戦場ビジュアル第２段

`TacticalSurface.cpp` が地表の高さとマス選択、`TacticalUnits.cpp` が隊列・装備・荷車、`TacticalStandards.cpp` が揺れる軍旗と幌を担当する。`TacticalVisualTests.cpp` は地形と選択位置、兵の足元、布の法線を確認する。地表・植生・門は `TacticalTerrain.cpp`、衝撃と地形に沿うリングは `TacticalEffects.cpp`。生成元のOBJと素材を保ち、新しい版の素材は `Tools/prepare_battle_cinema.py` で作成する。詳しくは [BATTLE_VISUALS_V2.md](BATTLE_VISUALS_V2.md)。
## UEのマップ第３段

序章の護送経路と戦後の達成方法は `NewGame/JourneyOpening.cpp`、実際の車の進行は `StrategistJourneyObjectives.cpp`。`TacticalOpeningPresentation.cpp` が軍議と戦果の表示内容、`TacticalOpeningInterface.cpp` が経路選択、`TacticalOpeningTests.cpp` が公開命令による勝利確認を担当する。詳細は [OPENING_UPGRADE.md](OPENING_UPGRADE.md)。

戦術ポーズ付き同時進行の時計・継続命令・経路は `NewGame/JourneyRealtime.cpp`、UEの入力接続は `TacticalRealtime.cpp`、操作欄は `TacticalRealtimeInterface.cpp`。既存の敵AIを計画と適用に分け、交戦・補給・護送の更新を手動指揮と共有する。任意切替の12秒周期の試作であり、詳細は [REALTIME_COMMAND_PROTOTYPE.md](REALTIME_COMMAND_PROTOTYPE.md)。

連鎖の合図待ちは `NewGame/JourneyChainSignal.cpp` で現在の予約と同一の計画だけを許可し、観測情報から全手の成立を確認する。`TacticalChainSignal.cpp` が発動・解除・発動後の停止を担当。予測は命令・戦況の更新時に行い、演出中は未来の解決結果を表示しない。通常の手動発動と同じ戦法処理を呼び出す。

伝令の報告は `NewGame/JourneyBattleWatch.cpp` が観測情報と味方の実際の損耗・移動結果から抽出する。`JourneyOrderRead.cpp` は経路の残りと進路なしを読み取る。`TacticalBattleWatch.cpp` は演出後まで報告を保留し、`TacticalBattleWatchInterface.cpp` が履歴・カメラ復帰を担当。詳細は [BATTLE_WATCH.md](BATTLE_WATCH.md)。

行軍計画は `JourneyMarch.cpp` が地点・到着後の命令、`JourneyRealtimeRouting.cpp` が区間と全体の経路を担当する。時計・同時移動は `JourneyRealtime.cpp` に残した。UE側は `TacticalMarch.cpp` が命令と表示、`TacticalMarchInterface.cpp` が計画画面、`TacticalMarchOverlay.cpp` が森でも見える経路を担当する。詳細は [MARCH_PLAN.md](MARCH_PLAN.md)。

地形の高さと稜線の接続キャッシュは TacticalSurface.cpp、地表とHEXは TacticalTerrain.cpp、橋・集落・畑と背景キャッシュは TacticalMapScenery.cpp、曲線の水路と川岸は TacticalMapWater.cpp に分担。TacticalMapMesh.h は共通の上向き地表メッシュを作る。オリジナル岩素材と斜面への混合は prepare_map_art.py。仕様・素材の生成プロンプト・確認結果は [MAP_VISUALS_V3.md](MAP_VISUALS_V3.md)。

## UEの拠点と森の視認性

TacticalFortifications.cpp が公開された都市と任務地点の建築・旗、TacticalFoliage.cpp が観測済みの表示部隊に追従する葉の透過を担当する。形状は make_battlefield_props.py、素材は prepare_field_readability.py。透過には表示用の部隊情報だけを使い、未知の敵の座標を渡さない。詳しくは [FIELD_VISUALS_V4.md](FIELD_VISUALS_V4.md)。

## UE序章の記録（2026-10-26）

`NewGame/JourneySave.hpp` が保存セッションの入口。アーカイブは世界・戦闘・セッションの３CPPに分け、検証は `JourneySaveValidation.cpp` に置く。UEの状態変換は `TacticalSession.cpp`、ファイル保存は `TacticalSaveStorage.cpp`、自動保存は `TacticalCheckpoint.cpp`、確認と画面は `TacticalSaveMenu.cpp` / `TacticalSaveInterface.cpp`。変更時は [JOURNEY_SAVE.md](JOURNEY_SAVE.md) の互換性と再挑戦の資源整合を確認する。

## 画面の責務分割（2026-10-26）

`TacticalInterface.cpp` は組立、`TacticalChrome` は共通装飾。戦闘ヘッダー・武将カード・命令・伝令・地図の札・出会いはそれぞれ `TacticalBattleHeader.cpp` / `TacticalRosterInterface.cpp` / `TacticalCommandsInterface.cpp` / `TacticalBattleFeed.cpp` / `TacticalMapLabels.cpp` / `TacticalEncounterInterface.cpp`。座標、肖像の比率と各画面の意図は [UI_VISUAL_REFINEMENT.md](UI_VISUAL_REFINEMENT.md)。

## 戦場の視点と隊形（2026-10-26）

`TacticalCamera.cpp` に視点操作、`TacticalFormation` に代表兵の配置、`TacticalLabelLayout.cpp` / `TacticalLabelLeaders.cpp` に観測済み部隊札の配置と引き出し線を分けた。操作と、描画がシミュレーションを変えない検証は [BATTLE_VIEW_UPGRADE.md](BATTLE_VIEW_UPGRADE.md)。

## 連鎖の予約を読む画面（2026-10-26）

`TacticalChainInterface.cpp` が顔付き手順カード、`TacticalChainOverlay.cpp` が表示中の担当と対象を結ぶ点線、`TacticalChainVisual.h` が色・状態名を担当する。`TacticalChainPresentationTests.cpp` と視点検証で、予測済み・停止・後続未判定、地図番号の並べ替えを確認。詳細は [CHAIN_VISUAL_UPGRADE.md](CHAIN_VISUAL_UPGRADE.md)。

## 戦場の環境素材と光（2026-10-26）

`prepare_landscape_finish.py` がバージョン付きの地面・木立・岩・草・水と照明、`make_landscape_details.py` が新しい岩の形状を担当。`TacticalSurface.cpp` で連続する稜線、`TacticalTerrain.cpp` で幹・枝・樹冠と法線、`TacticalMapWater.cpp` で深浅のある川を描く。[設定と検証](LANDSCAPE_VISUAL_REFINEMENT.md)。

## 戦法のカットインと演出（2026-10-26）

表示内容は TacticalCinematicRead.cpp、見た目は TacticalCinematicStyle / TacticalInkStroke / TacticalCinematicInterface.cpp、人物絵は TacticalCutinPortraits.cpp、自動の視点は TacticalCinematicCamera.cpp、3D効果は TacticalTacticEffects に分担。TacticalCinematicTests.cpp と視点検証で、実戦果・公開時点・失敗・スキップ・表示だけの視点変更を確認。[仕様と素材](TACTIC_CINEMA_UPGRADE.md)。

## 城郭と山の背景（2026-10-26）

城郭は `TacticalFortressBackdrop.cpp`、山は `TacticalMountainBackdrop.cpp`、外縁の地面は `TacticalBackdropGround.cpp`、背景専用の頂点共有は `TacticalSceneryMesh.h`。`TacticalBackdropTests.cpp` は盤外配置と戦闘データの不変性を確認する。`TacticalMapScenery.cpp` のキャッシュは選択変更で背景を再生成しない。[仕様・素材・確認結果](FORTRESS_BACKDROP_UPGRADE.md)。

## 兵の関節と動作（2026-10-26）

`TacticalSoldierMotion` が観測済みの一手から関節と陣形の補間を求め、`TacticalInfantry` が腕・脚・武器をメッシュの変換へ変える。`TacticalUnits.cpp` は部隊・荷車・旗とバッチ更新に集中する。`TacticalInfantryTests.cpp` は公開時点・未知の敵・関節と武器の接続・一時停止・状態の不変性を確認する。モジュールはCPP間の名前の混入を避けるためunityビルドを使わない。[実装と21検証群](INFANTRY_MOTION_UPGRADE.md)。

## 戦闘中の担当と行動段階（2026-10-26）

`TacticalActivity` は表示中の担当・対象・段階・色、`TacticalActivityRead.cpp` は通常の報告の公開点、`TacticalActivityMarkers.cpp` と `TacticalActivityOverlay.cpp` は向きと対象の盤上表示を担当する。札、武将カード、対象欄へ同じ読み取り結果を接続した。`TacticalActivityTests.cpp` は実連鎖・公開済み損害・未知の敵・支援と停止・状態の不変性を確認。[仕様と22検証群](BATTLE_ACTIVITY_UPGRADE.md)。

## 戦法の抑揚と受け渡し（2026-10-26）

`TacticalSpectacle` は戦法ごとの視点と公開済みの衝撃、`TacticalSignatureEffects.cpp` は大きな斬光と波、`TacticalCinematicLens.cpp` は一時的なブルーム等を担当する。`TacticalCinematicRelay.cpp` は次の予約担当の顔と名前を表示し、次の成否は読まない。`TacticalSpectacleTests.cpp` と視点検証で、味方への支援、未発見の対象、停止、最後の手、OFF時の復帰を確認する。[仕様・実描画・23検証群](TACTIC_SPECTACLE_UPGRADE.md)。

## 連鎖の戦術記録（2026-10-27）

`TacticalChainReview` は実行イベントから各手の役割・成果・つながりを作り、`TacticalChainReviewRead.cpp` は現在の段階と観測情報から表示可能な記録を読む。`TacticalChainReviewMenu.cpp` は停止と開閉、`Rows` / `Interface` は画面、`Tests` / `UiTests` は保存・実連鎖・排他の確認を担当する。既存のlastChainを使い、保存形式を増やさない。[仕様と25検証群](CHAIN_REVIEW_UPGRADE.md)。

## 任務別の戦場構成（2026-10-28）

`NewGame/JourneyBattlefield.hpp` は三つの地形を文字の表で定義し、`JourneyMission.hpp` は任務・拠点・期限・配置を定義する。`StrategistJourneyObjectives.cpp` が出陣時に適用するので、移動・射線・AI・行軍・描画は同じ地形を使う。Unrealの配色・尾根高・樹木の縮尺は `TacticalBattlefieldStyle.h`、水と橋の方向は `TacticalMapWater.cpp` / `TacticalMapScenery.cpp`、烽火台は `TacticalFortifications.cpp`。共有検証は `tests/JourneyBattlefieldTests.cpp`、実描画と選択レイの検証は `TacticalVisualTests.cpp`。追加・編集の説明は [任務別の戦場構成](BATTLEFIELD_VARIETY.md)。

地表の細部は `TacticalGroundDetail.h`、共通の護送経路から道・轍を作る処理は `TacticalMapRoads.cpp`。道の整地と部隊の足元・選択は `TacticalSurface.cpp` の同じ高さを使う。`TacticalMapDetailTests.cpp` が南の林道と街道の表示一致・キャッシュ更新・描画の不変性を確認する。川岸は `TacticalMapWater.cpp` に分離している。


任務別の周辺景観は `TacticalSceneryLayout.h` に集約。農村は `TacticalVillageBackdrop.cpp`、河港の荷船・桟橋は `TacticalRiverPort.cpp`、盤外の川は `TacticalSceneryWater.cpp`。`TacticalFortressBackdrop.cpp` と `TacticalMountainBackdrop.cpp` が構図のデータから城壁と峰を作る。`TacticalCamera.cpp` は同じデータで景観視点を合わせ、`TacticalBackdropTests.cpp` と `TacticalCameraTests.cpp` が三戦の差・非衝突・描画の不変性・カメラ追従を確認する。


## 軍議の戦場見取り図（2026-10-28）

`TacticalPreparationMap.h` は公開情報だけの表示データ、`TacticalPreparationMapRead.cpp` は次の任務の読み取り、`TacticalPlanningMap.h/.cpp` は地図とクリック座標、`TacticalPlanningMapInterface.cpp` は画面、`TacticalPlanningSelection.cpp` は地点・経路の選択を担当する。既存の作戦書とキーの接続は `TacticalNovelPlanInterface.cpp` / `TacticalEpisode.cpp`。`TacticalPlanningMapTests.cpp` は実出陣との一致、敵方針の非表示、4,536通りの座標、クリック、閲覧の不変性、案内料と出陣への引き継ぎを確認する。[操作と範囲](COUNCIL_MAP.md)。


## 軍議の担当と配置（2026-10-28）

`JourneyAssignment.hpp/.cpp` は指定条件と配置成立、`JourneyAssignmentOrders.cpp` は既存行軍への変換。`TacticalPlanningDuty.cpp` は公開操作、`TacticalPlanningDutyInterface.cpp` は担当パネル。戦後は `JourneyBattleStory.cpp` / `JourneyDrama.cpp`、保存は版4。`JourneyAssignmentTests.cpp` と `TacticalPlanningDutyTests.cpp` が実行と再開を検証する。[範囲と操作](COUNCIL_DUTIES.md)。


## 作戦立案の案内（2026-10-28）

`TacticalPlanningGuide.h/.cpp` は公開地形だけから地点名・命令の文章・仮経路を作る。`TacticalPlanningGuideRead.cpp` は武将選択・理由・確認文の接続、`TacticalPlanningDutyInterface.cpp` は①誰→②どこ→③何の手順、`TacticalPlanningMapInterface.cpp` は地図と確定済み三人の一覧。選択と確定は別操作。`TacticalPlanningGuideTests.cpp` は公開情報の分離、全地点へのHEX経路、選択時の不変性と誤確定の防止を確認する。


## 難易度と作戦の見本（2026-10-28）

`JourneyDifficulty.hpp` に敵兵率と期限追加、`JourneyPlanExample.hpp/.cpp` に三戦の見本と軍議での変更を集約。実際の出陣は `StrategistJourney.cpp`、難易度の保存は版5。UEの新規開始の初期値は `TacticalField.cpp`、操作は `TacticalAccessibilityInterface.cpp` / `TacticalPlanningExample.cpp`。`JourneyAccessibilityTests.cpp` と `TacticalAccessibilityTests.cpp`、両難易度の `JourneyPlaythroughTests.cpp` が実行と継続を確認する。[仕様](BATTLE_ACCESSIBILITY.md)。


## 戦役の進展と会話・戦果の分岐（2026-10-28）

現行UEの新規本編は `ResetCampaign()`。`JourneyCampaign.cpp` が進展と役目、`JourneyCampaignDrama.cpp` が短い本幕と河港での人物別会話、`CampaignMissionDefinition` が北橋／南橋の配置を扱う。新戦役の二戦目は `CaptureCamp`、旧Escortは旧セーブの継続用。`RequiredHoldTurns` と `TurnBudget` は実績を次の条件へ反映する。UEの `OpenJourneyEntry` は軍議を作戦書へ、戦後を短い結果へ接続。`JourneyCampaignPacingTests.cpp` / `TacticalCampaignPacingTests.cpp` が通し・会話分岐・実戦果・移行を検証する。[批評調査と仕様](PACING_REVIEW.md)。

戦後の準備実績に応じる短い掛け合いは `NewGame/JourneyPreparationDrama.cpp`。既存の撤退・損耗・約束の会話を保ち、その後へ実績に沿う３行を足す。

前戦の実績から次戦の配置案を選ぶ処理は `NewGame/JourneyPlanAdvice.cpp`。理由・担当は `PlanExample` の同じデータで表示と採用に使う。未採用案の紫マーカーは `TacticalPlanningMap.cpp`。[条件・操作・制約](TACTICAL_PLAN_ADVICE.md)。

固守の継続解除と現在の行動権の説明は `Unreal/Source/GunyuTactics/TacticalGuardControl.cpp`。操作と資源・行動権の不変性は `TacticalGuardControlTests.cpp` で確認。[操作と制約](GUARD_COMMAND_FLOW.md)。


戦法の捕捉対象と単独／連鎖後の成立見込みは `Unreal/Source/GunyuTactics/TacticalTacticTargets.cpp`。敵札と足元の共通色は `TacticalTargetVisual.h`、切替操作は `TacticalTacticTargetInterface.cpp`。[操作・予測の境界・検証](TACTIC_TARGET_READ.md)。


隣接1歩の仮配置と移動後の戦法は `Unreal/Source/GunyuTactics/TacticalTacticPositions.cpp`。操作の確定は `TacticalPositionCommands.cpp`、番号付きの地図と比較欄は `TacticalPositionInterface.cpp`。[通常移動との一致・観測の境界・保存](TACTIC_POSITION_COMPARE.md)。


守備の後任と交代後の条件は `Unreal/Source/GunyuTactics/TacticalReliefRead.cpp`、実際の2移動／2件の行軍指示と順次演出は `TacticalReliefCommands.cpp`。選択は `TacticalReliefInterface.cpp`。仮選択は保存せず、実移動・実指揮で守備を評価する。[操作・通常ルールとの関係](TACTICAL_RELIEF.md)。


明示した守備交代の実績は `NewGame/JourneyRelief.hpp` / `JourneyRelief.cpp`。通常移動・実戦法・同時進行の実移動から段階を進め、最初の実更新で判定する。戦後会話の追加は `JourneyReliefDrama.cpp`、UEの戦後事実は `TacticalStoryPresentation.cpp`。`tests/JourneyReliefStoryTests.cpp` で段階・互換・閲覧の不変を、`TacticalReliefStoryTests.cpp` で実操作から個別ノベルまでの接続を確認する。[守備交代の記憶](RELIEF_STORY.md)。


交代の反省からの軍議案は `NewGame/JourneyReliefAdvice.cpp`。`RetryAtCouncil` は出陣前へ巻き戻しつつ、確認済みの交代だけを `retryRelief` に分離する。`AdaptReliefPlanExample` は公開地形と履歴から担当・理由を生成。保存版10、`tests/JourneyReliefAdviceTests.cpp` で巻き戻し・到着・互換、`TacticalReliefAdviceTests.cpp` で実戦後から軍議・地図・採用・再出陣を検証する。[操作と制約](RELIEF_ADVICE.md)。


戦闘中の後任の準備と現在の命令は `TacticalReliefReadiness.cpp`。捕捉コピーで現在の守備を評価し、通常の `TacticalReliefRead.cpp` に接続。守備隊の行軍・追撃だけを明示して止める。検証は `TacticalReliefReadinessTests.cpp`。[操作・情報・時間の制約](RELIEF_READINESS.md)。


後任の待機進路と閉塞の判別は `JourneyRealtimeRouting.cpp` の `ReliefApproach`。通常の行軍の地形・捕捉コピー・探索を使う。UEの表示と後任だけの指示は `TacticalReliefApproach.cpp`、破線・閉塞の印は `TacticalPositionEffects.h`。共通とUEの `*ReliefApproachTests.cpp` が通常移動・厳密な指示置換・霧・保存を確認する。[操作と制約](RELIEF_APPROACH.md)。
