# Wave Track文書と浮動Propertiesの描画退役

2026-12-02（日本時間）。Wave Track文書、浮動Wave Properties、浮動Wave Track Propertiesの背景、タブ、欄の見出し、状態表示、枠、ボタン、チェックとスピンを専用Reskia面へ移した。AppKitが時刻・数値・Part名の入力とアクセシビリティを提示し、既存の文書と浮動窓が選択、候補、検証、編集履歴を扱う。空のPartではイベントのタブと入力を隠し、同じ文書でイベントのあるPartへ戻せる。従来のJUCE描画は互換構成に残る。[専用面](../../apps/desktop/src/editors/WavePropertyControls.cpp) · [標準と互換のバイナリ経路](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/binary-routes.txt)

## 候補と入力

基準は展開済みarm64 `afb7223d8b3e269341156cbb8d9ace7981971dd7b25001ae3dac18c861af0bf0`。受入候補は `0701f5c228ce7ee86597bc29440c96033d4bfae731ed964c79671faeb29fc3e4`、署名ZIPは `9f8476152ee484a9d6bcc2e2e58524d893acb47a64c67297a56f7ae3296380fe`。外部作業ディスク上で標準Releaseと互換構成をビルドし、それぞれ160件と159件のCTestが通過した。ZIPから別ディレクトリに展開し、署名と固定版Reskiaのハッシュを検証した。[候補のハッシュ](../../local/juce-retirement-dec01/wave-track-surfaces-candidate.ZVotAp/sha256) · [標準CTest](../../local/juce-retirement-dec01/wave-track-surfaces-candidate.ZVotAp/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/wave-track-surfaces-candidate.ZVotAp/compat-ctest.log)

同じ `Layer Study.pro` 一式を試行別に複製した。Layer HostのWave Part 1を展開し、レイヤーbのChimeをダブルクリックするとWave Track文書、選択してF11でWave Propertiesを開く。トラックの見出しを選択してF11でWave Track Propertiesを開く。[固定素材](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/materials.sha256) · [試験手順](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/acceptance.py)

## 画面、入力と保存

英語1280 ptと日本語900 ptを1×／2×で比較した。各画面の4タブでAXの名称、値、有効状態、位置が一致した。旧画面で無効な静的テキストとして出る数値欄は、AppKitで無効な入力欄として出るため、比較で入力欄に揃えた。読取値と時刻欄の枠、タブ輪郭、文字の描画には画素差がある。AppKitから採取した3枚の診断PNGにも、撮影時に表示していたタブの内容と入力欄が含まれる。強制した初回失敗で状態表示を出し、倍率変更の失敗で直前のフレームを保持し、2×への復帰後も3画面で操作できた。[文書の比較](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/final-document-en2-comparison.txt) · [項目の比較](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/final-item-ja1-comparison.txt) · [トラックの比較](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/final-track-ja2-comparison.txt) · [診断PNGの比較](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/final-track-diagnostic-comparison.txt)

独立したRIFF検査で、英語2×から保存した4種類のSGPが先行候補と全バイト一致し、別起動で同じ値を表示した。ProjectとWave素材も全バイトを保持した。[RIFFの照合結果](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/final-riff.json)

| 入口 | 操作と変更箇所 |
| --- | --- |
| Wave Track文書 | Part 2の空表示とPart 1への復帰、Part VolumeのEsc、TabでPart Variationsへ移動。Variation ModeをNo Repeatへ変更。`waph` のモード値0→3。Undoで入力と、Redoで変更後と一致。 |
| Wave Properties | 配置元をChimeからPulseへ変更。`DMRF` 内のWave GUIDだけが変化。 |
| Wave Propertiesの時刻 | Startの40 msをEscで取り消し、25 msをReturnで確定。`waih` の開始が250,000×100 ns。Undoで入力と、Redoで変更後と一致。 |
| Wave Track Properties | Wave Part Nameに `Wave Proof` を入力してReturn。`UNAM` を追加。 |

Music Timeも同じLayer Studyの作業コピーで確認した。Wave Trackの時刻方式フラグを解除し、120 BPMで配置時刻をtickに変換して入力を作った。Start Tickの40をEscで取り消し、25をReturnで確定した。`waih` の開始だけが25 ticksになり、先行候補、Undo／Redoと別起動の保存結果を全バイトで照合した。[入力の生成](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/prepare-music.py) · [別起動の値](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/music-reopen/wave-again.ax) · [保存ハッシュ](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/music.sha256)

## 音声と保管

再生Variationを固定した作業コピーで、入力と4種類の保存結果からtick 0〜6,144を48 kHz、16-bitステレオの192,000フレームへ書き出した。5本とも先行候補と全バイト一致した。配置元をPulseに変更した保存結果と開始時刻を25 msにした保存結果を別プロセスで開き、48 kHzのCore Audio callbackからそれぞれ27,648と24,912フレームのWave出力を観測した。Stop後のピークは2回とも0だった。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は最終統合試験へ引き継ぐ。[範囲WAVとCore Audioの照合](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/audio-final/report.json) · [配置元変更後のCore Audio](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/audio-final/final/item/core-audio.json) · [時刻編集後のCore Audio](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/audio-final/final/item-time/core-audio.json)

受入証拠1,497ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-wave-track-surfaces-2026-12-02.tsv)

## 次の比較基準

段階3の文書固有面を続ける。`Path Study.pro` のTreeで `EditMap.cdp` の子文書を開き、Chord Path and SignpostsのPalette・節点・接続と、Map Detailsへ切り替えたときの同じグラフを照合する。スクロール・節点と接続の編集・Undo／Redo・保存と別起動は既存の証拠を比較に使う。Wave Toolsのコンテキストメニューは共通ポップアップの退役項目へ引き継ぐ。[Chord Pathの試験素材](macos-juce-retirement-chord-path-scrollbars-2026-11-30.md#候補と入力) · [Map Detailsの保存基準](macos-juce-retirement-chordmap-choices-2026-12-01.md)

## 2026-12-05の独立Wave Track文書

既存のAppKit Wave Properties本文を独立Wave Track文書にも接続し、Part、イベント、Wave候補、時刻と数値欄、4つのタブをAppKitの子文書へ直接載せた。`Layer Study.pro` のChimeから開いた文書で、英語1280 pt・2×および日本語900 pt・1×の独立方式は `activeDocumentHasPeer=false`、英語2×の共有方式は `true` だった。中間候補 `8e9db847…` で空のPartに配置元欄が残る問題を再現した。空のPartでは4つのタブとイベント入力を一緒に外し、Chimeを持つPartへ戻ると再表示する。[Wave Trackの実装](../../apps/desktop/src/editors/WaveEditor.cpp) · [中間候補の保管台帳](../../local/external-storage/juce-retirement-native-wave-track-document-first-candidate-2026-12-05.tsv)

英語・日本語の独立と英語の共有で、空のPartからの復帰、Part Volumeの取消し・Tab、Variation ModeのNo Repeat、Apply Settings、Undo／Redoを確認した。日本語では初回描画失敗から復旧し、英語ではF1を閉じるとPart Volumeの入力欄へ戻った。保存SGPは3試行・先行 `2d6e375e…`・別起動で全バイト一致し、`waph` のモード値だけが0→3に変わった。SHA-256は `b7afa64797dcbf2788e60c42501fa8c802baf48ffe16e6534cb6b3061992f9f1`。浮動Wave PropertiesではChimeからPulseへ変更し、変化が `DMRF` 内の参照GUIDに限られることを照合した。[動作記録](../../local/juce-retirement-dec01/appkit-native-wave-track-document-proof.ka79vN/) · [保存RIFFの比較](../../local/juce-retirement-dec01/appkit-native-wave-track-document-proof.ka79vN/native-document-riff.json)

英語2×でWave event 93,888画素、Project Wave source 88,704画素、Apply Placement 14,400画素、Apply Settings 9,600画素が先行と一致した。AppKitのタブはAXでラジオボタンになり、チェック欄のAX境界には周囲1 ptの差がある。一覧の選択や文字・描画の差分は状態別に記録した。Variationを固定した保存結果のtick 0〜6,144を48 kHz、16-bitステレオで書き出し、192,000フレームのWAVが先行と全バイト一致した。SHA-256は `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`。新規プロセスのCore Audioコールバックは48 kHzでWave 23,552フレームを確認し、2回の停止後のピークは0だった。[画素とAX](../../local/juce-retirement-dec01/appkit-native-wave-track-document-proof.ka79vN/visibility-document-comparison.txt) · [範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-wave-track-document-proof.ka79vN/audio-document/report.json)

受入候補のarm64実行ファイルSHA-256は `752a123ba5c18bda57350d0ae25f3e81e4a4a8e93ae014f6fed6edf2b0dc0784`、ZIPは `45c86706d05977027f0d93a8d4e0ba371cce0f6dbcbaf1067768ecd788ab88bf`、実行ファイルの `__text` は `52e274b090f51c3de874f024761998f08f4b0c77eaefc1986ab07925b53f70d8`。標準160件、比較159件のCTestが通過した。製品74オブジェクトのJUCE描画・文字・画像への直接参照、描画140オブジェクトのJUCEヘッダー依存、製品81オブジェクトの旧コマンド型参照は各0件だった。標準の `juce_graphics` 18入力と `juce_gui_basics` 5入力は段階6cに引き継ぐ。候補268ファイルと資料437ファイルをアーカイブし、ハッシュと展開アプリの署名を確認した。[署名候補と監査](../../local/juce-retirement-dec01/appkit-native-wave-track-visibility-signed.ByOQWI/) · [保管台帳](../../local/external-storage/juce-retirement-native-wave-track-document-2026-12-05.tsv)
