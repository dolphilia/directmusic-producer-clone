# AudioPathのルーティング表の共用化

AudioPathのMix Group、Bus、BufferとEffects Listを共用の列、行選択とAXへ移した。Effects Listの部品が効果ごとのクリック、編集、ドラッグとドロップを受け持ち、表は行位置と描画範囲を渡す。接続がない行には効果の部品を作らない。[AudioPathの表と操作](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [共用表](../../apps/desktop/src/appearance/NativeFixedTable.cpp)

arm64署名済み実行ファイルのSHA-256は `0331991bbfdd694651ec8f62700666d5d76f44e91e89ed61d3156450df8b763c`、ZIPは `b80cba03a91b2191c52c6211018b47276ee817900502744ce71a9621351df436`。標準160件、比較159件のCTestが通過した。`TableListBox` の直接生成は3から2翻訳単位に減った。描画専用61オブジェクトのJUCEヘッダー参照は0件で、リンクには `juce_graphics` 18入力、`juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-audiopath-routing-table-signed.sNesFl/)

`Path Designer Proof.pro` の `Path Study.aup` でSendの減衰−600、ドラッグのEscと枠外解放、順序確定とUndo／Redoを先行 `efc5ecc2…` と照合した。別起動では先頭の効果からFirst Takeが開いた。日本語1×では表の初回描画障害から復旧し、英語と同じ保存AUPを得た。英語2×ではRoute Propertiesの取消しと、Buffers欄を空にして接続を解除した保存、Undoを照合した。8状態の表各402,240画素が先行と一致し、行のAX幅は840→838 ptだった。試験用ドライバーはAppKitシートを主窓のAX階層から読み、現在のテキスト欄を使うよう更新した。[日英の試験](../../local/juce-retirement-dec01/appkit-audiopath-routing-table-proof.1LlYoQ/) · [表の画素比較](../../local/juce-retirement-dec01/appkit-audiopath-routing-table-proof.1LlYoQ/table-pixel-comparison.txt)

並べ替え後のAUPのSHA-256は `dea2478ceb4c0cd35e85f3e4475c04d43cb06739204ca01c001dc4d0a89ab7f9`、接続解除後は `dd34dc4782b64317352dea90f85e50301a3a6718b6fd4adc573cdb66e18eb2a1`。両方とも先行と全バイト一致した。[保存ハッシュ](../../local/juce-retirement-dec01/appkit-audiopath-routing-table-proof.1LlYoQ/saved-comparison.sha256)

署名候補265ファイル、試験資料259ファイルをCT2000X8に保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-audiopath-routing-table-2026-12-04.tsv)

## 2026-12-05の独立ルーティング表の列入力

独立AudioPathのMix Group、Bus、Buffer、Effects Listの列見出しをAppKitのポインター入力とAXへ接続した。Reskiaは表の既存の列位置と幅を使い、AppKitからのドラッグを列幅の変更へ渡す。Escはドラッグ開始時の四列の位置と幅を復元する。最初の候補ではクリック後に列見出しがフォーカスを取ったため、修正候補 `51d94b2c…` でルーティング表のフォーカスを保持した。共有方式の入力も再試験した。[共用列の実装](../../apps/desktop/src/appearance/NativeFixedTable.cpp) · [署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/package/>)

`Path Study.aup` の独立英語2×ではMix Groupの幅が199→231 pt、日本語1×では127→159 ptとなった。Escで両言語の四列の座標が完全に戻り、再度ドラッグを確定した後も `AXOutline AudioPath signal routing` にフォーカスが残った。英語2×の通常・ホバー・押下・解放は各80,448画素、ドラッグ中・確定後は各80,544画素が先行と一致した。列幅操作の前後でProject全ファイルが全バイト一致した。[日英・共有の列とフォーカス](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/live/>) · [画素比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/live/header-pixels.json>)

PaletteのWavesReverb1を末尾へ追加したAUPは `f4d4608333b49e16e719117da3d07b7f1499668414b41d9bb21a2292a08885e5` で先行と一致した。0〜3,072 tickの48 kHz・96,000フレームの範囲WAVも編集前後それぞれで一致した。48 kHzのCore Audioでは274コールバック、初回DLS出力23,040フレーム、2回のStop後のピーク0を確認した。[保存AUP・範囲WAV・実機再生](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/live/audio/summary.json>)

## 2026-12-05の独立ルーティング表のスクロールバー

独立AudioPathの縦と横のスクロールバーをAppKitの入力とAXへ接続した。矢印、つまみとAXの値を表のビューポートに渡し、横方向の表示位置は見出しにも反映する。`Path Study.aup` の作業コピーにMix-in Bufferを44本追加し、既存4本と合わせて48行を表示した。[共用表の接続](../../apps/desktop/src/appearance/NativeFixedTable.cpp) · [素材と生成条件](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rails-accepted.L4hu8c/live/>)

縦の矢印は英語2×・日本語1×とも0→24→0 pt。つまみで英語は639 pt、日本語は776 ptへ移動し、どちらも40行目以降の表示と先頭への復帰を確認した。英語2×の狭い浮動子窓で横バーは0→20→0 ptだった。日本語では縦バーの初回描画障害の後、同じ操作を実行した。操作前後のProject全ファイルは全バイト一致した。英語2×の縦バーは各36,936画素を先行と比較した。初期と下向き矢印の移動後は全画素一致し、上向き矢印の復帰で1,090画素、つまみ移動後と先頭復帰後で各2,180画素に差があった。最大チャンネル差は8だった。[日英の画面・AX・画素](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rails-accepted.L4hu8c/live/>)

ad hoc署名済みarm64のSHA-256は `078e0e8a01acec9025285b7ad9998881aa80fcd13d95232b1f57f229b1fc5211`、ZIPは `0ed7c55468e2d9ac7cc88c1973d2e4ebbd58fb6cbcc17bca93b9e8ba94655ba2`。展開後の署名、標準160件・比較159件のCTestと候補・再リンクのコード一致を確認した。74製品オブジェクトの直接描画参照、142描画オブジェクトのJUCEヘッダー参照、81製品オブジェクトの旧コマンド型参照は各0件。残るGUIリンクは `juce_graphics` 18、`juce_gui_basics` 5入力。候補268ファイルと試験資料294ファイルをCT2000X8へ保管した。[署名とリンク監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rails-accepted.L4hu8c/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-audiopath-rails-2026-12-05.tsv)

列の幅変更・EscとPaletteの操作を再試験した。Paletteで保存したAUPと編集前後の範囲WAVは先行と一致した。Core Audioでは48 kHz・274コールバック、初回DLS出力24,064フレーム、2回の停止後のピーク0を確認した。[保存と実機再生](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rails-accepted.L4hu8c/live/audio/summary.json>)

## 2026-12-05のEffect Paletteの区切り線

独立AudioPathの区切り線をAppKitのポインター入力とAXに接続した。ToolGraphの左右でも同じ部品を使い、ドラッグ開始時の配置をEscで復元する。幅変更は既存のペイン配置へ渡す。[共用の区切り線](../../apps/desktop/src/appearance/AppKitDesignerDivider.h)

英語2×ではEffect Paletteの幅237→211 pt、日本語1×では153→127 ptを確認した。Escと逆方向のドラッグ後は双方のケースで元の幅と座標に戻った。ToolGraphの左右を両言語で再試験し、英語2×では幅193／188 ptを別プロセスで復元した。区切り線の操作でProjectの全ファイルは変化しなかった。同じ候補でAudioPathの列幅・Esc、Paletteの挿入と保存を再試験した。[日英の画面と保存比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-divider-accepted.Gqkvcx/live/>)

署名済みarm64実行ファイルSHA-256は `f56060240c0e74450f337dfb7e26bb3a65d777af15678fa16cb40b9e24b3f18d`、ZIPは `2c84861782a0d821de06345b76b4f102ae91bdf62319f301c8b37af728d3aa41`。標準160件、比較159件のCTest、展開後の署名と監査用コードの一致を確認した。候補268ファイルと試験資料273ファイルを照合してCT2000X8へ保管した。[署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-divider-accepted.Gqkvcx/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-audiopath-divider-2026-12-05.tsv)

## 2026-12-05のEffects Listの配置と文書履歴

各Bufferの効果名と表示幅を表の更新時にまとめ、行の描画、効果のヒット領域、AXとドラッグ表示で共用した。先行候補でも、独立AudioPathでドラッグしたあとにCmd+Zが表へ届かず、並べ替えたAUPのまま保存された。クリック時にAppKitのresponderと表のフォーカスを復元し、英語2×、日本語1×と共有ウィンドウで並べ替え後のUndo／Redoを確認した。独立英語では別起動で並べ替え後の行を開き、接続解除とPaletteからの挿入も同じ候補で再試験した。[表の実装](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [画面と保存データ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-effect-focus-accepted.Z1Zfc1/live/>)

英語2×の通常、Send選択、ドラッグ中、Esc後、範囲外ドロップ後、並べ替え後の最初の3行は各241,344画素が先行と一致した。AUPではSendと `First Take` の順序だけが入れ替わり、並べ替え後の保存データは先行候補と全バイト一致した。範囲WAVは並べ替え前後とも同じSHA-256で、両候補とも48 kHzで274回のCore Audio callback、DLSのPCM、Stop後のピーク0を確認した。[画素比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-effect-focus-accepted.Z1Zfc1/live/effect-layout-pixels.json>) · [RIFF・WAV・Core Audioの照合](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-effect-focus-accepted.Z1Zfc1/live/audio/summary.json>)

署名済みarm64実行ファイルSHA-256は `adbb4e83c28a5554583a8e9f5498d6235054d860a81c1618aa3923082ecfa10c`、ZIPは `d14669cbed0db51d00314b5dff262b7d4322e94f2b1f0eb03e48456bb8ccca1f`。標準160件、比較159件のCTest、展開後の署名と監査用コードの一致を確認した。候補268ファイルと試験資料296ファイルを照合してCT2000X8へ保管した。[署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-effect-focus-accepted.Z1Zfc1/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-audiopath-effect-focus-2026-12-05.tsv)

## 2026-12-05の独立ルーティング表の行入力

独立AudioPathのMix Group、Bus、Buffer、Effects ListをAppKitの行ビューとAXへ接続した。スクロール位置と列幅は共用表から取得し、JUCEのEffects List部品を独立方式で生成しなくした。独立の英語2×と日本語1×では効果のダブルクリック、並べ替え、Esc、範囲外ドロップ後の保持、Undo／Redoを確認した。強制した初回の描画失敗から日本語で復旧し、英語で別起動後の効果の順序を確認した。接続解除、Paletteからの挿入、列幅操作と共有ウィンドウも再試験した。[行ビューと表の実装](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [実行結果](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rows-review.2rygX8/live/>)

48行の縦はEnd／Homeで0→639→0 pt、ホイールで0→39→0 ptとなった。矢印とつまみ、狭い窓の横20 ptと復帰も確認した。ReturnでBusesを開いた後、Escで名前欄へフォーカスが移ることを確認した。文書peerを外す候補では同じケースとTab往復を再試験する。英語2×の最初の3行は比較した6状態で各241,344画素が一致した。保存AUPと範囲WAVも先行候補と一致し、48 kHzのCore Audioでは275回のcallback、DLSのPCMとStop後のピーク0を確認した。[画素比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rows-review.2rygX8/live/effect-layout-pixels.json>) · [RIFF・WAV・Core Audio](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rows-review.2rygX8/live/audio/summary.json>)

署名済みarm64実行ファイルSHA-256は `0311f16801dbcbeb0f0b5b03d42de698d7e157d8cc133fb02be2dcf84c5bf4f7`、ZIPは `0bd34c157759009d9375a1c2cd2f2c9765a31b0797168ae700078ee8fd7ef884`。標準160件、比較159件のCTest、展開後の署名と監査用コードの一致を確認した。候補268ファイルと試験資料424ファイルを照合してCT2000X8へ保管した。[署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-rows-review.2rygX8/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-audiopath-rows-2026-12-05.tsv)

## 2026-12-06の独立AudioPathの文書枠

単独AUPとSegment内AudioPathの名前、ルーティング表、Palette、区切り線と操作ボタンをAppKit文書枠へ直接載せた。日英それぞれで `activeDocumentHasPeer` が `false` だった。名前欄の取消し、確定、各所有ファイルだけの更新と別起動を照合し、日本語IMEで未確定の「あこ」を取り消して元の値を確認した。Move Laterが無効になった直後に表に戻り、Undo、Redo、再度Undoを保存データで確認した。Returnで開いたBusesをEscで閉じると行に戻り、TabでPalette、Shift+Tabで表へ戻った。[日英・所有ファイル・フォーカス](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/designer/>) · [表のキー・ホイール操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/keyboard-native-en-audiopath/keyboard/>)

表の列幅と縦横スクロール、効果ドラッグ、Palette挿入、接続解除、初回の描画障害からの復旧、共有ウィンドウを再試験した。英語2×の6状態では各241,344画素が一致し、並べ替えたAUPと範囲WAVも先行候補と全バイト一致した。日英の別起動で親Segmentを48 kHzで自然終了まで再生し、DLS 72,000フレーム、配送とcallback欠落0件、終了後のピーク0だった。[画素](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/effect-layout-pixels.json>) · [保存AUP・WAV・Core Audio](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/audio/summary.json>)

署名済みarm64実行ファイルSHA-256は `112a8f62ddc0fd8f80380e848062ffeb0616f855065fcafbb089695da0a00a0b`、ZIPは `76c1c2d2211b13c595d39ca117aea83ad7544808f0c93bc38d32927e2dd0db30`。標準160件、比較159件のCTest、展開後の署名と監査用コードの一致を確認した。描画専用142オブジェクトのJUCEヘッダー参照0件、固定リンク入力は `juce_graphics` 18件と `juce_gui_basics` 5件。候補268ファイルと試験資料769ファイルを照合してCT2000X8へ保管した。[署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/package/>) · [保管台帳](../../local/external-storage/juce-retirement-direct-audiopath-2026-12-06.tsv)
