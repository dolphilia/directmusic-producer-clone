# 実施計画

**macOS C++版のJUCE描画退役は完了した。** 編集ホストとGUI部品をAppKitに移し、既定macOS ReleaseからJUCE描画とGUIリンクを外した。[完了判定](macos-juce-rendering-retirement-completion-plan.md#2026-12-06の完了判定) · [旧計画と受入履歴](macos-juce-rendering-retirement-plan.md)

[JUCE描画退役後のCライブラリ導入と保持型UI移行計画](macos-post-juce-integration-plan.md)は、退役完了候補を基準に、OSサービス、ウィンドウ管理、IME、保持型UIを製品へ接続する順序と受入条件を扱う。

[macOS版でHALion 7を標準音源として使う計画](macos-halion-default-synthesizer-plan.md)は、1台の共有ラック、Band・Sequenceの音色選択、先読み、内蔵エフェクト操作を接続する順序と実機の受入条件を扱う。

[ProducerでHALionを使いこなすための利用ガイド制作計画](macos-halion-user-guide-plan.md)は、2026-12-08に9章の初版と操作検証を完了した。[利用ガイド](../guides/halion/README.md) · [検証記録](../development/halion-guide-verification-2026-12-08.md)

[macOS版DirectMusic Producer ガイドブックの調査と執筆計画](macos-producer-guidebook-plan.md)は、同梱ヘルプ50項目の割り当て、全14章の初稿、刊行前の実機確認とPDFの作成手順を扱う。[初版原稿](../guides/producer/guidebook.md)

[macOS版ProducerのHALion連携拡張計画](macos-halion-integration-expansion-plan.md)は、Producer内のミキサーとオートメーションから、分割WAV、音色の試聴と移行、Sonicの待ち時間短縮、奏法の選択までの実装順と受入条件を扱う。HALion 7の3系統出力と、両製品の音色ブラウザーの一覧を別起動で照合した。[実装単位と着手条件](macos-halion-integration-expansion-plan.md#実装単位と着手条件) · [調査と実測記録](../development/halion-integration-opportunities-2026-12-08.md)

**Windows追加調査の反映は[Windows追加調査をmacOS版に反映する計画（9ceedcdd）](macos-windows-gui-followup-9ceedcdd-plan.md)に従う。** 新しいチャットからは[継続用プロンプト](macos-windows-gui-followup-9ceedcdd-prompt.md)を使う。[前回の5a6974aa計画](macos-windows-gui-followup-5a6974aa-plan.md)はWGUI-06-01で統合受入を終え、その候補と記録を今回の基準にする。

[Rust版再構築計画](rust-reconstruction-plan.md)は、[完了した試作とCPAL検証](rust-prototype-cpal-validation-plan.md#7-最終判定)を引き継ぐ。現行Mac版との比較、Windowsクラシックスタイルの適用、2文書の共通画面から統合受入までの順序を扱う。[継続用プロンプト](rust-reconstruction-prompt.md)

[C版プロトタイプの実装計画](c-prototype-implementation-plan.md)は、Ganesh GLES対応済みReskiaの採用、Clayへの移行、文書・音楽処理のC移植と受入条件を扱う。[継続用プロンプト](c-prototype-implementation-prompt.md) · [Reskiaの採用版とANGLE Metal接続](c-prototype-implementation-plan.md#3-reskiaの採用版とangle-metal接続)

[macOS C++版のReskia描画移行計画](macos-reskia-rendering-migration-plan.md)は、現行のJUCEウィンドウ内でシーケンストラックの描画を切り替える試作から、クラシック外観の共通部品とAppKitのウィンドウ管理への移行までを扱う。[継続用プロンプト](macos-reskia-rendering-migration-prompt.md)

[macOS C++版に残るJUCE描画のReskia移行計画](macos-reskia-remaining-rendering-plan.md)は、共通部品・文書画面・Timeline・文字入力と画面合成の比較基準、および旧計画の実施記録として保持する。

[macOS版の縦型Segment実験機能](macos-vertical-segment-plan.md)は、同じSegmentウィンドウ内で時間が下から上へ進む表示と編集を追加する。添付の配置図、トラック別の引継ぎ、実施順と受入条件を扱う。[継続用プロンプト](macos-vertical-segment-prompt.md)

[macOS C++版のヘルプ再構築計画](macos-help-reconstruction-plan.md)は、原版Helpに対応する記事、目次・索引・検索、F1での案内、配布時の受入を扱う。最初にPattern Trackの説明とPropertiesを確認する。[継続用プロンプト](macos-help-reconstruction-prompt.md)

[Windows 98 SEでの原版スクリーンショット採取計画](windows-98-producer-screenshot-plan.md)は、UTMで動くDirectMusic Producer原版から、共通部品・ドック・Timeline・各Designerの操作前後を採り、macOS C++版の比較項目へ対応付ける。[継続用プロンプト](windows-98-producer-screenshot-prompt.md)

[MicrosoftのDirectMusic Producer原版をmacOSで動かす計画](original-producer-macos-runtime-plan.md)は、原版の取得とWine／Windows VMでの起動・編集・発音の手順と受入条件を扱う。[調査メモ](../development/original-producer-macos-research-2026-11-21.md)

[旧UIF計画](macos-original-gui-refinement-plan.md)と[原版GUIの資料台帳](macos-original-gui-source-register.md)は、従来の資料・実施記録・残件を参照する入口。先行再構築は一時中断し、以下のR0〜R7・GUI-01〜07の記録を比較と回帰に引き継ぐ。

R7のMac配布候補を照合済み。同じMac Release候補でS1の共通画面と新規Project、S2の編集・境界再生・WAV／SMF、S3のBand・DLS試聴・Wave配置と別起動を照合した。StylePlayerの狭い画面を修正し、S4の生成・別起動・Motifの個別停止を修正候補で照合した。同じ候補でS5の外部・埋め込み参照とBuffer別WAVを照合した。S6では参照欠落・保存失敗から復旧し、別起動後のWAVを照合した。GUI-07Bの本体と子窓を修正し、3種の表示・閉鎖後の再生対象・別起動を確認した。Timelineの拍線・選択・CC、スクロール後の入力と保存値、WAV／SMFを照合した。PropertiesとTransportは2文書で入力順・保存先・再演奏を照合した。Band子窓は表と格子を修正し、親のRoom、狭い画面、保存と再演奏を照合した。展開した配布候補で起動・新規・保存・別起動とS1〜S6の範囲WAVを照合した。R0の音響録音・聴取とR3の物理MIDI実機の確認が残る。[Bandの検証](../development/reconstruction-r7-band-2026-11-12.md) · [配布候補と対応表](../development/reconstruction-r7-distribution-2026-11-12.md)。[Timelineの検証](../development/reconstruction-r7-timeline-2026-11-12.md) · [PropertiesとTransportの検証](../development/reconstruction-r7-properties-2026-11-12.md)。[実施順序](directmusic-producer-macos-reconstruction-plan.md#今後の実施順序) · [原版画像に対応する作業](original-gui-fidelity-plan.md#優先して詰める差) · [S1の検証](../development/reconstruction-r7-gui-2026-11-12.md) · [S2の検証](../development/reconstruction-r7-s2-2026-11-12.md) · [S3の検証](../development/reconstruction-r7-s3-2026-11-12.md) · [S4の検証](../development/reconstruction-r7-s4-2026-11-12.md) · [S5の検証](../development/reconstruction-r7-s5-2026-11-12.md) · [S6の検証](../development/reconstruction-r7-s6-2026-11-12.md) · [本体と子窓の検証](../development/reconstruction-r7-frame-2026-11-12.md)

[DirectMusic Producerに近いmacOS版の先行再構築計画](directmusic-producer-macos-reconstruction-plan.md)に、R0〜R7の受入条件と一時中断時点の実績を保持する。S3ではWave項目の時刻欄、Treeからの配置、参照先変更、保存・別起動・再演奏を一巡した。Style Designerの新規作成・一覧・Tree連動に続き、Motifの3タブと重ね再生を照合した。内蔵Patternは親Segmentへの保存・別起動・再演奏を照合した。外部Style参照、Compose Chords、固定Seedの反復も個別に照合した。[S4の統合受入](../development/reconstruction-gui-s4-2026-11-12.md)では同じProjectで共有Part、和声生成、重ね再生・個別停止、別起動を照合した。GUI-06Aでは4トラックの画面・保存値・別起動の再演奏を照合した。Helpに基づくParameter Controlの追加と曲線は別起動とWAVまで照合した。Segment TriggerとScript Trackの参照・保存・別起動・再演奏も照合した。AudioPath Designerは効果の編集と別起動のミックスWAVを照合した。Buffer別FileOutputも、保存済みProjectの2本の独立WAVとミックスを照合した。Containerは設計用のリンクと実行用の埋め込み、別起動の参照復旧を照合した。ToolGraphはPChannel割当と列順、Parameter Controlを含む別起動の演奏まで照合した。Script DesignerとMessage WindowはSource修正・診断・別起動の再演奏を照合した。[Script Designerの検証](../development/reconstruction-gui-script-designer-2026-11-12.md)[ToolGraphの検証](../development/reconstruction-gui-toolgraph-2026-11-12.md) · [Containerの検証](../development/reconstruction-gui-container-2026-11-12.md) · [FileOutputの検証](../development/reconstruction-gui-file-output-2026-11-12.md) · [次のケースと受入](original-gui-fidelity-plan.md#gui-06cと06dの受入手順) · [AudioPath Designerの検証](../development/reconstruction-gui-audiopath-designer-2026-11-12.md) · [Segment TriggerとScript Trackの検証](../development/reconstruction-gui-timed-events-2026-11-12.md)[Parameter Controlの検証](../development/reconstruction-gui-parameter-2026-11-12.md) · [GrooveとLyricの検証](../development/reconstruction-gui-groove-lyric-2026-11-12.md) · [Marker・Muteと4トラックの検証](../development/reconstruction-gui-marker-mute-2026-11-12.md) · [実施順序](directmusic-producer-macos-reconstruction-plan.md#11-次の具体的な作業と後続計画への接続) · [Wave項目の受入](original-gui-fidelity-plan.md#gui-05cの次の区切りwave項目と参照配置)

[原版GUIの調査結果を反映する計画](original-gui-fidelity-plan.md)は、コミット `e48dba8` のWindows調査をR1〜R7の実装・受入へ組み込む。GUI-01〜03の比較基準・文書操作・Sequence編集に続き、GUI-04の両時間方式のループと[Secondaryの複数枠](../development/reconstruction-gui-secondary-toolbar-2026-11-12.md)を確認した。[演奏WAV収録](../development/reconstruction-gui-wave-capture-2026-11-12.md)はReleaseで確認した。[演奏MIDI収録](../development/reconstruction-gui-midi-capture-2026-11-12.md)はPrimaryとMotif、[Style TrackとSegmentRef](../development/reconstruction-gui-nested-midi-2026-11-12.md)をReleaseで確認した。[手動Primary Queue](../development/reconstruction-gui-primary-queue-2026-11-12.md)の予約順とStopをReleaseで確認した。[文書のPrimary Queue](../development/reconstruction-gui-trigger-queue-2026-11-12.md)は保存・別起動・WAV・SMFまで確認した。[Invalidation](../development/reconstruction-gui-invalidation-2026-11-12.md)の3モードをWAV・SMF・仮想Core MIDIで照合した。[共有時計](../development/reconstruction-gui-shared-clock-2026-11-12.md)の連続追従、Primary単独停止と範囲書き出しをReleaseで照合した。[手動切替](../development/reconstruction-gui-nested-invalidation-2026-11-12.md)では入れ子とStyleを照合した。[S2の統合受入](../development/reconstruction-gui-s2-2026-11-12.md)を完了した。ツールバー・Timeline・保存／終了に続き、[Band子窓とPChannel](../development/reconstruction-gui-band-editor-2026-11-12.md)をReleaseで照合した。[Bandの演奏と所有](../development/reconstruction-gui-band-playback-2026-11-12.md)では、打楽器鍵盤と外部DLS、Styleの別起動試聴を確認した。[DLSとWaveのS3](../development/reconstruction-gui-dls-wave-s3-2026-11-12.md)では空のCollectionからの制作、保存、別起動の演奏を確認した。[Wave TrackのPart／LayerとVariation](../development/reconstruction-gui-wave-layers-2026-11-12.md)では表示・保存・演奏を照合した。[Wave項目Propertiesの検証](../development/reconstruction-gui-wave-properties-2026-11-12.md)では基本編集・別起動・Wave区間のWAV・欠落時のOpen Waveを照合した。[TreeからのWave配置と参照先の変更](../development/reconstruction-gui-wave-tree-2026-11-12.md)はReleaseで確定・取消しと別起動の演奏まで確認した。[Wave時刻欄とS3の統合照合](../development/reconstruction-gui-wave-time-s3-2026-11-12.md)で両時間方式の保存精度とS3を受け入れた。[作業順](directmusic-producer-macos-reconstruction-plan.md#11-次の具体的な作業と後続計画への接続) · [ケース別の受入条件](original-gui-fidelity-plan.md#残作業)

MacアプリとRIFF・Project、R3のTransport・SMF・Core MIDI／基本録音、R4のBand／DLS編集・保存・PCM再生、Wave文書・stereo PCM・配置・範囲audio exportを接続した。Bandの鍵盤範囲と移調を編集でき、内部MIDIモニターと演奏でDLSへ反映する。DLSとWaveの配置・保存・復元を同じProjectで確認した。400秒のWAVと、書き出し中の進捗・取消しを実機で確認した。TimelineのWave配置、Part管理、切り取り・貼り付け、再読込を確認した。[Wave Part管理の実装記録](../development/reconstruction-r4-wave-parts-2026-11-11.md)に確認範囲と未完了項目を記す。R0の実音照合などは未検証として引き継ぐ。

R0の参照・移植実証、R1の外枠、R2のSegment／Sequence、R3のTransport、R4のBand／DLS／Wave、R5のStyle／和声、R6の残りの編集・実行、R7の統合を順に進めてきた。[参照基準](../reference/directmusic-producer-macos-baseline.md)を出発点にし、原版を新たに実行できない部分は推定で補う。

[従来のMac開発計画](macos-development-plan.md)は、先行版をブラッシュアップする後続計画として保持する。R工程で成立した機能を引き継いでから見直し、同じ基盤を二度作らない。

前提は[技術スタックの採用](../decisions/0001-technology-stack.md)、[先行再構築の採用](../decisions/0003-producer-reconstruction-first.md)、[リポジトリ構成](../architecture/repository-layout.md)を参照する。旧Windowsの継続指示や旧受入条件は自動的には引き継がない。
