# ProducerでHALionを使いこなすための利用ガイド制作計画

2026-12-08策定。macOS版DirectMusic Producerで、HALion 7またはHALion Sonic 7を1台のマルチティンバー音源として使い、音色を選んで曲を作り、ミックスを保存してWAVに仕上げるまでを説明する。Absolute 7を導入済みの利用者と、GM中心の曲から始めたい利用者を想定する。ガイド制作の基準は、標準音源エディターの表示切替を含むコミット `1f20e69a` 以降のmacOS Releaseとする。制作開始時に実際に使うアプリ、macOS、VST3、ライブラリを記録する。[HALionの実装計画](macos-halion-default-synthesizer-plan.md) · [採用した共有ラック](../decisions/0011-halion-default-instrument.md) · [両製品の統合検証](../development/halion-integrated-release-2026-12-08.md)

## 成果物と構成

- 利用者向けの正本を `docs/guides/halion/README.md` に置く。冒頭から「最初の1曲」「用途別の操作」「HALion 7とSonic 7の対応表」「症状別の復旧」へ進めるようにする。各章は同じディレクトリに分け、完成後に `docs/README.md` の索引から案内する。
- 操作手順には開始状態、製品名、使う画面、操作、期待する結果、つまずいたときの参照先を含める。日本語版Producerの実際のラベルを主に使い、言語や製品で見つけにくい項目には英語名を添える。PChannel、MIDIチャンネル、HALionのSlot、Program、Multi、AUX Sendを初出で短く定義する。[日本語UI用語の対応表](../reference/japanese-ui-glossary.md)
- 検証とチュートリアルで同じ小曲を使う。曲頭にPChannel 1のGMピアノとPChannel 10のドラムを置き、別パートにGM外の音色を加える。後半にBand切替を置き、音量、パン、Send、共有エフェクトの値を一つずつ変えて違いが分かる構成にする。既存の16パート検証Projectを対照に使い、チュートリアルのスコアは読者が手元のコンテンツから再現できるようにする。[16パートの検証記録](../development/halion-integrated-release-2026-12-08.md#halion-7)

## 章ごとの執筆範囲

| 章 | 読者ができるようになること |
| --- | --- |
| 1. 選び方と初期設定 | 作りたい曲に合わせてHALion 7かSonic 7を選ぶ。VST3・ライセンス・コンテンツ・MediaBay索引を確認し、`表示 → 再生 → MIDI・再生設定` の実機表記を確認してから、`Default Synthesizer` を選ぶ手順を書く。保存済みProjectの指定とアプリ既定値の優先関係、`表示` メニューのエディター開閉とチェック、`アドイン → プラグイン音源…` の `Default` 行を示す。 |
| 2. 最初の1曲 | 新規ProjectでSegmentを作り、Sequence Partにピアノとドラムを入力する。PChannel 1〜16とポートAの対応、ch 10のGMキット、試聴、Play、Save Project、別起動、WAV書き出しを一本の手順で行う。HALion 7の手順を主にし、Sonic 7の初期操作を該当箇所から案内する。PChannel 17以降や個別に音源を割り当てたパートの扱いは配線図の補足に置く。 |
| 3. 音色の探し方と保存 | BandとSequenceの両入口を示し、Sequenceで編集位置のBandを選ぶ仕組みを図で説明する。HALion 7では検索、GM番号、キット、ライブラリ名、Category / Sub Category、Style / Sub Style、同名音色を扱う。両製品でローカル単体Programを選ぶ手順と、Plug-in Instrumentsからラック全体のMultiを扱う手順を示す。試聴・確定・取消し・Undo／Redo・リンク切れ後の再選択を含める。 |
| 4. 編曲・Band切替・再生 | 曲中にBandを置く位置、音色とミックス値が変わる時点、保持音とサステインの挙動を説明する。HALion 7の先読みとポートB、スロットを使い切ったときの休符による再利用、準備中のPlayとStop、途中再生・ループを扱う。Sonic 7のGM音色切替の準備時間と単体Programの使い方を別の手順で示す。Style／Pattern・Motif・Secondaryの演奏と、外部MIDI入力からの試聴・録音は、実機で確認した経路を応用例に加える。 |
| 5. 音量・パン・演奏表現 | Bandの `Vol`／`Pan` の有効設定でBandごとの基準値を決め、Sequenceの `CCトラックを追加…` でCC7・10・11のカーブを描く。Bandを通過すると値が再送されること、ProducerからHALionへの配送方向、HALion Mixerの手動調整の保存先を説明する。CC64、モジュレーション、ピッチベンドは製品側で設定を確認できる例を採用する。 |
| 6. 内蔵エフェクトとオートメーション | HALionエディターでスロットのInsertと共有AUXを設定し、Reverbを `AUX FX 1` に、対象スロットに `Send → AUX FX 1` を追加する。CC91〜94のSend量、Quick Controls、MIDI Learn、公開VST3パラメーターを用途から選べる表にする。HALion 7では `Assign to New Automation` から `HALion Automation…` の `1/102=Reverb.Mix`、SequenceのCC102へつなぎ、CC91のパート別SendとCC102の共有Mixを個別に試す。曲中のDelay・EQ・Cutoffなどは、ノブの割り当てと音の変化を確認できた例を掲載する。 |
| 7. Sonic 7の手順と制約 | GM ModeでMultiを準備し、`GM Sound Names…` の `Factory GM` と個別の番号登録を説明する。GM番号表示とMIDI値、同番号の音色の選択条件、ch 10の扱い、単体Programを使うパートのBand間の条件を示す。GM外の音色は登録済みGM番号と単体ファイルの手順を扱う。共通MIDI CCとSonic側の `Learn CC` について、取扱説明書の記述とProducer上で確かめた操作を区別する。 |
| 8. 保存・移行・書き出し | Project、参照しているSegment、Multi、単体Program、インストール済みライブラリのうち何を移すか理解する。別起動で音色、配線、Mixer、AUX、オートメーションを確認する。全区間／範囲WAV、途中から書き出すときの状態復元、MIDIファイルで渡せる項目を整理する。HALionのMaster出力と、明示的なDLS／別プラグイン、Wave、ProducerのAudioPathを混ぜた場合の適用範囲を確認して図にする。 |
| 9. トラブルシューティングと参照表 | 「無音」「違う音色」「切替が遅い」「パンやSendが効かない」「別起動で変わった」「WAVの冒頭が違う」から辿れるようにする。状態表示、音源設定、PChannel、Bandの有効値、プラグイン／コンテンツ／単体ファイル欠落、エディターの範囲、古いオートメーション割り当てを順に切り分け、復旧後の試聴・再生で確認する。 |

章5・6の根拠には、ProducerのCCレーン操作とHALion 7の実機WAV、Steinbergの工場出荷時の割り当てを使う。AUX 1のパート別Sendと共有Reverb Mixは実測済み。AUX 2〜4、Quick Controls、Sonicの内蔵エフェクトは、ガイド制作時に製品・操作経路ごとに検証する。[CCレーンの操作記録](../development/reconstruction-gui-cc-2026-11-11.md) · [HALionのミキサー実測](../development/halion-mixer-2026-12-07.md) · [HALion 7のCC割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html) · [Sonic 7のCC割り当て](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)

## 制作順と受入条件

| 順序 | 作業 | 完了条件 |
| --- | --- | --- |
| 1 | 機能一覧と証拠を照合し、章の下書きと小曲の入力仕様を作る | 各操作例に適用製品、現行のメニュー経路、裏付け、追加検証の要否を紐付ける。既存の16パートProjectから流用する部分と、新規Projectから行う手順を決める。 |
| 2 | 初期設定・音色・再生の章を先に執筆する | Releaseの画面で、新規Projectから2製品それぞれのピアノ・ドラムを鳴らして保存する。同じPChannelでBandとSequenceの両入口を操作し、保存して別起動後に同じ音色を再演奏する。Sonicのブラウザーで選択を確定するGUI試行も行う。 |
| 3 | ミックスとエフェクトの章を執筆し、操作ごとに対照を取る | 左右パンと音量の変化を確認する。HALion 7ではCC91だけを変えた比較と、CC102だけを変えた比較を用意し、対照パートと共有AUXへの影響をWAVで区別する。CCレーン作成、名前入力による割り当て、保存後の反映まで画面から一巡する。SonicのCCとLearn CC、残りのAUXとQuick Controlsは、結果に応じて操作例または適用条件を記す。 |
| 4 | バージョン差、移行、再生・復旧の章を執筆する | 先読み済み再生、Band切替、途中再生と範囲WAVを照合する。作業コピーでプラグイン・工場コンテンツ・単体ファイルの欠落を個別に再現し、原因が分かる表示と復旧後の発音を記録する。オートメーションの対象名を変更した場合は、古い割り当てを見分けて再設定できる手順を確認する。 |
| 5 | 全章をガイドの文章と図の順に追い、索引を更新する | 初期状態から小曲を再現し、両製品で確認できる範囲の保存と書き出しを終える。日本語・英語のメニュー名、章間リンク、画像、音色名、CC番号を照合し、使用バージョン、確認日、制約、確認手段を明示する。 |

制作開始時の追試対象はSonicのブラウザーの選択確定と、HALion 7の名前付きオートメーション入力だった。先行試験ではSonicの発音と復元をPCMで確認し、HALion 7のReverb Mixのルートには検証スクリプトを使った。[Sonicの先行検証](../development/halion-integrated-release-2026-12-08.md#検証範囲と資料) · [Reverb Mixの先行検証](../development/halion-mixer-2026-12-07.md#aux-sendとreverb-mix)

### 2026-12-08の実施結果

| 順序 | 確認結果 |
| --- | --- |
| 1 | 現行Releaseと既存の受入記録を照合し、同一の4小節、9章、両製品の対応表を作成した。 |
| 2 | 新規のスコアで両製品のBandとSequenceから同じPChannelの音色を変更した。SonicのブラウザーでChooseを実行し、別起動の再生と全区間・範囲WAVを照合した。 |
| 3 | 両製品のCC7・10とHALion 7のCC91・102を対照WAVで確認した。実際のCCレーン作成とReverb.Mixの登録を確認した。CC92〜94、Quick Controls、SonicのLearn CCは資料と実測範囲をガイドに記載した。 |
| 4 | 4小節にBand切替を追加して書き出し、過去の冷間・準備済み再生と保持音の試験を案内した。3種の欠落と復旧、古いVST3パラメーター名の診断と再登録を照合した。 |
| 5 | 最初の1曲、用途別の操作、製品間の対応表、症状別の復旧を索引に接続した。日本語と英語のメニュー名、図版、文書間のリンク、検証範囲を照合した。 |

[利用ガイド](../guides/halion/README.md) · [機材、試験結果と証拠の保管先](../development/halion-guide-verification-2026-12-08.md)

## 証拠、図版、更新

- 手順・表の根拠は「Producerの通常画面で操作」「実機でPCM／WAVを照合」「プラグインの仕様で確認」「検証中」を区別する。音声ではライブcallback、WAV、物理出力の聴取を区別し、主張と対応する手段を記録する。初回ロード、準備済みのPlay、Band境界の時間を測る場合は、各条件と開始・終了点を添える。[先読みの測定方法](../development/halion-start-preload-2026-12-07.md) · [休符を使った切替の成立条件](../development/halion-silent-slot-reuse-2026-12-07.md)
- 図版は設定画面、PChannelとSlotの対応、CCレーン、AUXの配線、音色とパラメーターの割り当てなど、本文の手順を補う箇所で使う。実機画面には版と操作対象を添え、画像には代替テキストを付ける。配布できる自作スコアと音色参照で例を構成し、利用者自身のインストール済みコンテンツで再現する。
- 作業コピーと収録・WAVはRTL9210B-CGの `scratch/` に置き、完成した検証資料はCT2000X8のアーカイブに保管する。実行結果を `docs/development/` に記録する。利用ガイドからは、チェックアウトで読める文書と相対リンクで追える図版を参照し、外部ディスクの証拠は開発記録から辿る。[外部ディスクの運用](../development/external-storage.md)
- 新しいReleaseで機能や画面名が変わったときは、対応表と関連する操作例を同時に見直す。検証を増やした結果は根拠とともに更新し、古い測定値は測定時のバージョンを付けて保持する。初版の到達点は、ガイドだけで音源を設定し、各パートを鳴らして音量・パン・AUXを調整し、保存した曲を別起動からWAVにできることとする。
