# 内蔵Pattern Track PropertiesのPartタブ

段階2の1bで、`S4 Integration.pro` のTreeから `Embedded.sgp` を開いた。横Timelineで展開したPattern Partの左側を選び、F11からPattern Track PropertiesのPartタブを表示した。比較基準は新規ファイルの種類一覧を受け入れた署名済みarm64候補 `2ea01f190c1d906db55f2b2e77f15b192f2e0a46a81342db3b9bafc8a733fba3`。ZIPは `a30e029327d3db603b4fa6508ddef4f2ed7f36c16332114bafd0072b43304bf5`、入力のProjectは `9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a`、Segmentは `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655`。[候補と起動設定、入力の全ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-reference-en2/>)

英語1280 pt・2×で、独立したポップアップが欄の直下に開き、リストモデルが11 ptの行を提供することを確認した。ログでは `Detached choice list` と `Combo list items` が実行された。矢印を押してからEscで閉じ、直前の値・欄のフォーカスに戻ることを確認した。作業コピーのファイルは全バイト同じだった。[通常操作の再現](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/probe-pattern-track-part-combos.py>) · [画面・AX・ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-reference-en2/>)

| 欄 | 初期値 | 候補と一覧の寸法 |
| --- | --- | --- |
| Variation Lock ID | None | None・1-create、80×24 pt |
| Variation Play Order | in order from first | 5候補、99×57 pt |
| Default Play Mode | Fixed | 7候補、114×79 pt |
| Fixed reference／Chord Level | Absolute／Chord Level 1 | Fixed referenceは3候補・114×35 pt。Chord/Scaleで同じ欄がChord Levelに切り替わり、4候補・114×46 pt |

比較用の編集は、Lock IDの `1-create`、Playの `with no repeats`、Fixed referenceの `to Key`、Play Modeの `Chord/Scale`、Chord Level 4の順にする。各候補は同じ入力から別作業コピーを作る。保存と別起動、Undo／Redo、`prth` と `prfc` の独立比較を行う。音声は固定範囲WAVとCore Audioの実機で比較する。[編集操作の再現](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-pattern-track-part-combos.py>) · [先行のPartタブ](ui-fidelity-uif-06-13-2026-11-15.md) · [モードと参照](ui-fidelity-uif-06-14-2026-11-15.md)

作業ツリーでは `PatternTrackPanel` の4欄を `ClassicComboPaint` と `ClassicChoicePopup` に接続し、表示中の一覧を既存の `--snapshot-alert-choices` で採取できるようにした。入力・保存のコマンドは既存のPart編集へ渡す。[作業中の接続](../../apps/desktop/src/editors/ProducerProperties.cpp#L4801)

作業中の署名済みarm64候補は実行ファイル `ba77d236c5c257a2d29277cf6c4b4c6bfb4eb0561e47ba665dcfc11c5ca498bc`、ZIP `3f99f7a81b225202fbce1fcdb18b61220c8295f6442d37a684ba9f2ae3ec5fff`。全160 CTestが通過した。英語2×で4欄とFixed reference／Chord Levelの両状態を開き、上表の位置と寸法、Escでの値と欄への復帰が一致した。専用AppKitパネルを6回開いた記録があり、この操作列の旧 `Combo list items` は0件だった。各一覧の輪郭を比較すると、Lock IDは7,680画素中660画素、Play Orderは22,572画素中3,951画素、Play Modeは36,024画素中3,863画素、Fixed referenceは15,960画素中1,480画素、Chord Levelは20,976画素中2,528画素に色差があった。差は一覧の文字領域に収まった。[展開候補・署名・CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-track-part-combos-native/>) · [英語2×の通常表示とフォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-native-en2/>)

英語2×の個別作業コピーに前述の5操作を行い、保存、Chord LevelのUndo／Redo、別プロセスでの値の復元を確認した。両候補の各段階のSGPとProject内のファイルが全バイト一致した。独立RIFF照合では `prth[150]` のPlay Modeが14、`prfc[18]` のLock IDが1、`prfc[19]` の参照レベルが3、`prfc[21]` のPlayが3だった。Undoで参照レベルだけが0になり、Redoと別起動では3に戻った。確定後のSGPのSHA-256は `aab1012b6d71ed2ce2c89eb01ec80f22b5faa95b4e186c300c541e2aa428222b`。[旧候補の保存と復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-save-verified-reference-en2/>) · [専用パネルの候補での保存と復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-save-verified-native-en2/>) · [RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-riff.json>)

日英1×／2×の通常比較では、日本語の長い候補で従来の省略記号が出ず、文字が一覧右端で途切れることを確認した。また、開いている間に元の欄の文字背景が選択色になった。Partタブの4欄に行の省略と押下時の文字背景を指定し、4欄を開く操作から再試験する。省略を指定するのはこの4欄。共用の候補描画についても対象外の欄を回帰試験する。[差が出た日本語2×の通常表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-native-ja2/>) · [日本語2×の旧表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-reference-ja2/>)

## 文字を調整した候補

省略と背景を調整した署名済みarm64の実行ファイルは `8294946f7b56c3ecc227a26975377f5812a06a6f584c49edfd3a4ecc16031927`、ZIPは `9e57cf416c8133f30fa5776a78120781c48545705f048efda53fcea19d5a31c4`。標準Releaseで160 CTestが通過した。日英900／1280 pt・1×／2×で4欄と両参照状態を再試験した。一覧と各行の配置およびクリック範囲、AXの名前と有効状態、Escで値を維持して欄へ戻る操作が一致した。日本語の長いPlay Order候補の省略と、開いている欄の白い文字背景を画像で確認した。開いている欄と候補行の文字幅の最大差は日本語で1×が5画素、2×が2画素、英語で1×が6画素、2×が1画素だった。[各状態の幅・輪郭・候補行の座標](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-screens.json>) · [署名とCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-track-part-combos-ellipsis/>)

| 一覧 | 英語2×の差分画素 | 日本語2×の差分画素 |
| --- | ---: | ---: |
| Variation Lock ID | 660／7,680 | 612／7,680 |
| Variation Play Order | 3,755／22,572 | 5,368／22,572 |
| Default Play Mode | 3,863／36,024 | 4,163／36,024 |
| Fixed reference | 1,480／15,960 | 2,821／15,960 |
| Chord Level | 2,528／20,976 | 2,528／20,976 |

入力からの5操作と保存・Undo／Redo・別起動を同じ候補で再試験した。独立比較の全ハッシュと `prth`・`prfc` の値は先の試験と一致した。`--snapshot-alert-choices` と `--snapshot-delay-ms 12000` で英語2×のLock IDを表示したまま撮影し、160×48画素の診断PNGを取り出した。通常の一覧撮影と異なる25画素のRGB差は最大1、PNGのSHA-256は `3ba6b1311e77a2a8018c4e1976d9a7039fcf2bec209927e1825bb46214a33c5f`。[再試験での保存・復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-save-verified-ellipsis-en2/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-riff.json>) · [診断PNG、実画面、保存・別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-diagnostic-en2/>)

英語2×の強制失敗では `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` に `initial` を指定し、開いたLock ID一覧のAppKit状態を撮影した。両変数を `resize` に指定した回は一覧を開いたまま1×に切り替え、2×に戻した。欄と一覧のログでReskiaの前フレーム保持を確認した。初回失敗後と倍率往復後の2×一覧はいずれも通常の7,680画素と一致し、Esc後のNone、確定後のLock ID 1、保存・別起動まで確認した。[初回の状態・復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-fault-initial-en2/>) · [倍率往復の状態・復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-fault-resize-en2/>)

## 保存後の再生

同じ変更を保存した両候補から0〜6,144 tickを48 kHz・ステレオで書き出した。全192,000フレームが一致し、WAVのSHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb` だった。[旧・新のWAVと入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-audio/>)

診断用dylibを外し、それぞれの保存Projectを別プロセスで開いてPlay From Startを押した。MacBook Proの内蔵スピーカーを使うCore Audioは両候補とも48 kHz、ピーク0.141311883926392、非無音1,590,287フレーム、自然終了後のピーク0だった。外部コールバック欠落、レンダー期限超過、ルーティング欠落はすべて0件。音響録音と聴取は統合試験に引き継ぐ。[実機の開始・発音・終了とWAVの照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-ellipsis-audio/report.json>)

## 長い一覧と共用経路の回帰

同じPartを共有する12参照を試験専用コピーに加え、参照ごとのLock IDを1〜12に設定した。合成した `Embedded.sgp` のSHA-256は `3a51919e149025915570696ec56bc3d258947c4dd3f02308a00f129f10d9f7e3`。旧・新ともにNone、1〜12、13-createの14候補で、最初は10行を表示した。一覧は80×112 pt、スクロールバーは8×110 pt。ホイールで13-create、HomeでNoneを表示し、Endで末尾へ移動した。EscでNoneに復帰し、作業コピーは全バイト一致した。差分は35,840画素中、先頭とHomeで1,028画素、ホイール後で1,347画素、Endで1,341画素だった。[長い一覧の生成と試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/probe-pattern-track-part-lock-scroll.py>) · [先行候補の画像とスクロール](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-long-visible-reference-en2/>) · [調整後の画像とスクロール](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-long-visible-ellipsis-en2/>)

行の省略を追加した共用パネルの回帰として、Signpost Group、Track Group、Activity Levelを同じ素材と英語2×で再試験した。先行試験と3一覧の全画素が一致し、編集、Undo／Redo、保存、別プロセスの復元の各ハッシュも一致した。異なる倍率の物理画面間の移動は統合試験に引き継ぐ。この候補でPartタブの4欄と連動する候補一覧を受け入れた。[共用選択一覧の回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-track-part-combos-signpost-regression-en2/>)
