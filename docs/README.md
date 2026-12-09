# 文書の入口

現在はMac版の先行再構築を一時中断し、R7で成立した編集・保存・演奏を基に、原版の外観と操作へ近づける作業を優先する。

| 文書 | 内容 |
| --- | --- |
| [macOS版DirectMusic Producer ガイドブック](guides/producer/guidebook.md) | 4小節の作例から、楽曲編集、動的な伴奏、音源・ミックス、書き出しと復旧まで。[調査と執筆計画](plans/macos-producer-guidebook-plan.md) |
| [ProducerでHALionを使いこなす](guides/halion/README.md) | HALion 7／Sonic 7を標準音源に設定し、最初の1曲、音色、編曲、ミックス、内蔵エフェクト、WAV書き出しと復旧までを行う利用ガイド |
| [Windows追加調査をmacOS版に反映する計画（9ceedcdd）](plans/macos-windows-gui-followup-9ceedcdd-plan.md) | 現在の実施順序、ケース別の資料と受入条件。[継続用プロンプト](plans/macos-windows-gui-followup-9ceedcdd-prompt.md) |
| [Windows重点調査をmacOS版に反映する計画（5a6974aa）](plans/macos-windows-gui-followup-5a6974aa-plan.md) | WGUI-06-01で統合受入済み。今回の比較と回帰に使う。[統合受入の記録](development/wgui-06-01-2026-11-20.md) |
| [macOS版の外観と操作を原版に近づける計画](plans/macos-original-gui-refinement-plan.md) | 旧UIFの比較・回帰記録、統合試験、再開点 |
| [原版GUIの資料台帳](plans/macos-original-gui-source-register.md) | 旧UIFの2コミットに含まれる全調査文書と画像の割当 |
| [Mac先行再構築計画](plans/directmusic-producer-macos-reconstruction-plan.md) | 一時中断中。R0〜R7の実績・残作業と受入条件 |
| [原版へ近づけるための参照基準](reference/directmusic-producer-macos-baseline.md) | 資料・コード・推定の区分、既知の差分、利用できる入力 |
| [日本語UI用語対応表](reference/japanese-ui-glossary.md) | DirectMusic固有用語と音楽・MIDI編集用語の推奨表記 |
| [UTMのWindows XP原版環境](development/original-producer-utm-xp-2026-11-23.md) | 原版の起動・試聴、復旧ISO、比較への使い方 |
| [macOSクリーンインストール後の開発再開](development/macos-clean-install.md) | チェックアウトの復元、macOS版の新規ビルド、CrossOverとUTMの退避・復旧 |
| [後続の近代化計画](plans/macos-development-plan.md) | 先行版の後で見直すM0〜M5の構想 |
| [リポジトリ構成](architecture/repository-layout.md) | 現在の配置、責務、依存方向 |
| [macOS版のネイティブサービスと保持型UI](architecture/macos-native-services-and-retained-ui.md) | ファイルサービス、浮動窓、行配置とアクセシビリティの接続 |
| [技術スタックの採用](decisions/0001-technology-stack.md) | C++20＋JUCE 9＋CMakeを採用した判断 |
| [C版の技術基盤と試作の受入条件](decisions/0006-c-technology-foundation.md) | 描画・IME・音声・文書処理の採用理由と試作条件。[C版の実装計画](plans/c-prototype-implementation-plan.md) · [Reskiaの採用版](plans/c-prototype-implementation-plan.md#3-reskiaの採用版とangle-metal接続) |
| [構成案の採用](decisions/0002-repository-layout.md) | 新旧環境の分離と配置の判断 |
| [先行再構築の採用](decisions/0003-producer-reconstruction-first.md) | 原版へ近づける方針を近代化に先行させる判断 |
| [開発環境・ビルド](development/building.md) | 現在実行できるコマンドと未実装範囲 |
| [実装・検証記録](development/reconstruction-progress-2026-11-10.md) | R0〜R1の実装、16件の試験、Mac操作と音声確認の範囲 |
| [TimelineのRelease回帰記録](development/reconstruction-r2-timeline-regression-2026-11-11.md) | トラック追加、範囲・矩形選択、Properties、拡大、保存・再読込と選択切替の修正 |
| [R2の実装・検証記録](development/reconstruction-r2-2026-11-11.md) | 23件の試験、Sequence・CC・Properties、GUI保存の独立解析と再読込 |
| [R3の実装・検証記録](development/reconstruction-r3-2026-11-11.md) | 28件の試験、primary・loop・境界停止、再生中更新・負荷計測とMIDI等の残件 |
| [SMFの実装・検証記録](development/reconstruction-r3-midi-2026-11-11.md) | SMF0／1とSegmentの往復、Mac 33件／core 32件、GUI保存物の独立解析（作成時点の記録） |
| [Core MIDIと録音の実装・検証記録](development/reconstruction-r3-core-midi-2026-11-11.md) | Mac 36件／core ASan 35件、実仮想機器の切断・再接続、GUI録音・Undo／Redo・再読込 |
| [SecondaryとTransitionの実装・検証記録](development/reconstruction-r3-secondary-transition-2026-11-11.md) | Mac 68件／core ASan 67件、個別停止、sample位置でのDirect／Bridge切替 |
| [Bandの実装・検証記録](development/reconstruction-r4-band-2026-11-11.md) | Mac 39件／core ASan 38件、Band子窓・所有コピー・Properties・pan／volume・再読込 |
| [DLSの実装・検証記録](development/reconstruction-r4-dls-2026-11-11.md) | Mac 45件／core ASan 44件、Instrument／Region／sample・EG1、音源割当・PCM再生・独立試聴 |
| [PCM編集・Region管理の実装記録](development/reconstruction-r4-pcm-2026-11-11.md) | Mac 50件／core ASan 49件、8／16-bit PCM trim・scale、参照loopの補正、Region追加・複製・削除・保存物の独立照合 |
| [Style試聴の実装記録](development/reconstruction-r5-style-audition-2026-11-11.md) | Mac 80件／core ASan 79件、所有Bandでの発音、Variation、Motifの小節境界と個別停止 |
| [Style文書・所有Bandの実装記録](development/reconstruction-r5-style-documents-2026-11-11.md) | Mac 78件／core ASan 77件、Pattern／Motif編集、Part共有と独立化、別プロセスでの再読込 |
| [Wave自動選択の実装記録](development/reconstruction-r4-wave-auto-variations-2026-11-11.md) | Mac 75件／core ASan 74件、Partロック、自動再生と再演奏、768,000 sampleの照合 |
| [Wave複数選択とVariationの実装記録](development/reconstruction-r4-wave-selection-variation-2026-11-11.md) | Mac 74件／core ASan 73件、一括編集、再生中の切替、1,536,000 sampleの照合 |
| [Waveループ編集の実装記録](development/reconstruction-r4-wave-loop-tools-2026-11-11.md) | Mac 72件／core ASan 71件、ゼロ交差・終端探索・連続Clone、保存・再読込 |
| [WaveとDLSの相互変換・拡大の実装記録](development/reconstruction-r4-wave-transfer-2026-11-11.md) | Mac 71件／core ASan 70件、Wave往復、選択からのループ設定、保存・試聴 |
| [PCM切り取り・貼り付けの実装記録](development/reconstruction-r4-pcm-clipboard-2026-11-11.md) | Mac 70件／core ASan 69件、Wave／DLS間のPCM挿入、ループとpool参照、保存物の独立照合 |
| [Wave文書・配置・書出しの実装記録](development/reconstruction-r4-wave-2026-11-11.md) | Mac 56件／core ASan 55件、mono／stereo PCM・所有Wave・Segment配置・範囲audio export、GUI書出し96,000 sampleの独立照合 |
| [Band鍵盤・移調・DLSモニターの実装記録](development/reconstruction-r4-band-monitor-2026-11-11.md) | Mac 60件／core ASan 59件、Bandの鍵盤範囲・移調、仮想MIDI入力、DLSとWaveを含むProjectの保存・復元・書き出し |
| [長時間の音声書き出しと取消し](development/reconstruction-r4-audio-export-2026-11-11.md) | Mac 62件／core ASan 61件、400秒のWAV、書き出し中の再生と取消し、既存の出力保全 |
| [TimelineでのWave配置編集](development/reconstruction-r4-wave-strip-2026-11-11.md) | Mac 63件／core ASan 62件、ドラッグ・長さ変更・削除・再読込、384,000 sampleの照合 |
| [Wave Part管理とイベントclipboard](development/reconstruction-r4-wave-parts-2026-11-11.md) | Mac 65件／core ASan 64件、Part編集、切り取り・貼り付け・復元、出力照合 |
| [先行再構築の初期仕様](architecture/producer-reconstruction-spec.md) | 根拠付きの画面状態、command、保存・発音規則 |
| [配置変更の記録](development/repository-layout-migration-2026-11-10.md) | 移動、内容保全、リンクと構成の確認結果 |
| [技術スタック調査](reference/macos-technology-strategy-2026-11-10.md) | 採用前の比較、公式資料、移植の論点 |
| [構成提案書](proposals/repository-structure-proposal-2026-11-10.md) | 今回採用した構成の背景と到達形 |
| [Windows資料索引](reference/windows-recovery.md) | 旧ソース・契約・検証記録への案内 |
| [計画書索引](plans/README.md) | 現在の実施計画への入口 |
| [別リポジトリへの作業依頼の履歴](issues/README.md) | クラシック外観の初期実装とProducerでの受入記録 |

現行設計は`architecture/`、採用理由は`decisions/`、操作・検証手順は`development/`へ置く。旧資料内の「次の作業」は、現在の実施指示ではない。
