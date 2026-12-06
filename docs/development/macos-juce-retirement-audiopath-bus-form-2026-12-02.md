# AudioPath DesignerのAdd/Remove Busesの親フォーム

段階2。標準Releaseの親フォーム、見出しと5つのボタンを `AudioPathBusesContent` のReskiaビューに移した。左右の一覧も同じ親のAppKitビューに接続し、行、選択とスクロールバーをReskiaで描く。AppKitがフォーカス、AX、ポインターとキーを受ける。従来のAudioPath編集がバスの追加可否、初期値、Reset、確定時の検証を扱い、元文書のリビジョンを確認して保存する。[フォーム](../../apps/desktop/src/appearance/AudioPathBusesContent_mac.mm) · [一覧](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [編集コマンド](../../apps/desktop/src/editors/AudioPathEditor.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `a85c01ce79f53c5445a5acdeed3856ef3f5fe0c2f97c0b6db7ff16478aba0452` |
| 比較用ZIP | `a2a20a87a9aa2c807fd6f882f3cd0e67eae947fa232fe568a7b81ec5b67df5f7` |
| 展開済みarm64実行ファイル | `c3148b1a8c9bb86f93915b058df98f68085004a19f5a9e9b5102d61504f67547` |
| アドホック署名済みZIP | `51acf5ab56dbb4e15fbd9acdbe02fbf7d4ce8def00c4522d27c5b07033f44625` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Bus Routing Proof.pro` | `c012f4c53dcebf9d97d979c7019aba7baab1d06b17cf88f930b793777f9fd41b` |
| `Bus Study.aup` | `50f80ac1294316403181fb3188e678be37f31de4cd42f886d2304a3e8e049bf1` |
| `Bus Cue.sgp` | `2a47c7037bf5c5823284c044f569c89934d28e197e7bba39c83fa590441bef41` |

署名済み候補はZIPから空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。フォームと一覧のコンパイル依存および未解決シンボルにJUCE参照はなかった。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補・署名・描画依存](../../local/juce-retirement-dec01/audiopath-buses-form-final-candidate/) · [標準Release](../../local/juce-retirement-dec01/audiopath-buses-form-final-release-ctest.log) · [比較構成](../../local/juce-retirement-dec01/audiopath-buses-form-final-compat-ctest.log)

## 表示と入力

`Bus Routing Proof.pro` の作業コピーを開き、Treeの `Bus Study.aup` から入力BufferのBusセルを選び、Returnで開いた。英語1280 pt・2×では比較候補と同じ `524,328,507,299` ptに開いた。初期の左右の一覧はそれぞれ92,352画素が一致し、親フォーム全体では606,372画素中6,449画素に差があった。AppKitが報告するボタンのAX矩形は描画矩形の各辺より1 pt広い。先行と同じOKからCancel、利用可能、使用中、Remove、Reset、OKの順でTabが進み、初期の無効なAddを飛ばした。Reverb Sendから下矢印でChorus Sendへ進んでもAddは無効で、一覧でのReturnはフォームを開いたままにした。[先行の表示](../../local/juce-retirement-dec01/audiopath-bus-parent-baseline-en2/) · [作業候補の英語2×](../../local/juce-retirement-dec01/audiopath-buses-form-final-en2/) · [先行のTabとReturn](../../local/juce-retirement-dec01/audiopath-buses-form-prior-keys/) · [作業候補のTabとReturn](../../local/juce-retirement-dec01/audiopath-buses-form-final-keys/)

空の一覧からMonoを入れると1行、Stereoを入れるとLeftとRightの2行になった。ResetでLeft／Rightに戻し、片方を削除してEscで閉じると入力ファイルのハッシュが一致した。Rightだけにして確定し、保存、Undo／Redo、別起動で再表示を確認した。[操作と保存](../../local/juce-retirement-dec01/audiopath-buses-form-final-en2/)

日本語900 pt・1×で同じ編集と保存を確認した。日本語900 pt・2×と英語1280 pt・1×ではTab順、下矢印による選択、ReturnとEscを照合した。日本語2×のReverb SendではAppKitが追加不可のツールチップを表示した。[日本語1×](../../local/juce-retirement-dec01/audiopath-buses-form-final-ja1/) · [日本語2×](../../local/juce-retirement-dec01/audiopath-buses-form-final-ja2/) · [英語1×](../../local/juce-retirement-dec01/audiopath-buses-form-final-en1/)

ID 32〜43を持つ既存文書では、ホイールで先頭から末尾へ移動し、スクロールバーの矢印、つまみのドラッグとEnd／Homeでも移動した。先行との画像差は使用中一覧で先頭716画素、末尾692画素だった。選択とスクロール後にOKを押して無変更保存し、AUPのSHA-256 `744d6e14f6456f69242d4ee42035fd3e23b89cd9546bf35295cb7bdc16bf643b` を保持した。[未知バスの表示・スクロールと無変更保存](../../local/juce-retirement-dec01/audiopath-buses-form-final-long/)

Treeの `Bus Cue` の子AudioPathも開き、Rightのみの確定後に `Bus Cue.sgp` を保存した。Escで閉じた試行では元のハッシュを保ち、確定時は埋め込み側の `Bus Cue.sgp` だけが更新された。別起動で埋め込み側のRightを確認した。[埋め込み編集](../../local/juce-retirement-dec01/audiopath-buses-form-final-embedded/)

## 診断と復旧

`--snapshot-audiopath-choices` は親フォームと両一覧を1,014×598 pxで出力した。英語2×の実画面との差は606,372画素中24,511画素で、最大RGB差は2だった。親と一覧に `PRODUCER_AUDIOPATH_BUSES_SURFACE_FAILURE` と `PRODUCER_AUDIOPATH_BUS_LIST_SURFACE_FAILURE` を設定し、三つの初回失敗時にAppKitの状態表示を撮影した。別試行で同じ画面を2×→1×→2×と往復させ、三つのサーフェスで前フレームを保持した。往復後は親の606,372画素と左右の各92,352画素が全て一致した。両試行で復旧後のRightへの変更、保存・Undo／Redo・別起動を照合した。[診断PNG](../../local/juce-retirement-dec01/audiopath-buses-form-final-en2/diagnostic.png) · [初回失敗の状態表示](../../local/juce-retirement-dec01/audiopath-buses-form-final-initial/parent-initial-status.png) · [倍率往復と再保存](../../local/juce-retirement-dec01/audiopath-buses-form-final-resize/)

診断入口を共用するInsert New Effectは、同じ候補で初期フォーカス、7行の一覧、二段階の取消し、FileOutputへの切替と名前欄を再試験した。診断タイマーを16秒に設定した再試行で一覧のPNGを確認した。[Insert New Effectの回帰試験](../../local/juce-retirement-dec01/audiopath-buses-form-final-effect-diagnostic-recheck/)

## 保存値と音声

独立RIFF照合で、Rightのみの保存後に `bsid=1`、チャンネル数2、PChannelのルートを確認した。独立AUPと埋め込みDMAPはそれぞれ、生成Buffer GUIDを揃えると先行のバイト列に一致した。埋め込みのSGPはDMAP以外のバイトを全て保持した。[RIFF・保存ハッシュの照合](../../local/juce-retirement-dec01/audiopath-buses-form-final-summary.json)

独立AUPをAssign to Primaryで `Bus Cue.sgp` に組み込んだ。0〜3,072 tickの48 kHz・16-bitステレオWAVは96,000フレームで、先行との全バイトが一致した。SHA-256は `13d478ef5632c1e4b15b3723a813de239339aced07e6ccbaa729cf6b03ca3b97`。左は全サンプルが0で、右は元のステレオ出力の右と全サンプルが一致した。MacBook Proのスピーカーを出力に選んだCore Audioでは初回と別起動後の両方でDLS発音48,000フレーム、ピーク0.013011185452342、2秒で自然終了した。終了後のピークとルーティング・描画期限・外部コールバックの欠落は0だった。物理画面間の移動と音響録音・聴取は統合試験で確認する。[実機再生と範囲WAV](../../local/juce-retirement-dec01/audiopath-buses-form-final-audio/)
