# JUCE描画退役の比較基準と静的依存

2026-11-30。起点は C++ 版の Git `680d341a` と JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`（9.0.5）。ユーザーの作業ツリーには退役計画・継続プロンプトと関連文書の差分があり、実装差分はなかった。計画と従来の比較記録を引き継いだ。[正本](../plans/macos-juce-rendering-retirement-plan.md) · [退役の依存追跡](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

| 比較対象 | SHA-256 |
| --- | --- |
| 先行arm64 ZIP | `bd990008e3c7c1e287e515d0450f7106ed53ca0aaddd6e7ec66a3f5beca88028` |
| 展開候補の実行ファイル | `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` |
| 同梱固定版Reskia（署名後） | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 今回の `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| 同じProjectの `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |
| 日本語900 ptの元設定 `tree.settings` | `94c952310753667f596edc48d8afbfeee1b1c455a47379416088184c04351611` |

候補は外部ディスクの `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/release-audit/fresh/`。同じZIPと再展開済みアプリ内の2本を再ハッシュし、`codesign --verify --deep --strict` と `lipo -archs` を再実行した。arm64・アドホック署名。素材は隣の `workspace.i1OOBG/materials/` のProject一式8本と設定1本のハッシュを再照合した。従来のSequence単独試験の同名SGPには `88c17a7f…` がある。今回はツリー経由のProject一式の `5e89930a…` を使う。[展開候補と材料の来歴](macos-reskia-workspace-release-2026-11-30.md#再実行と台帳への対応) · [Sequence単独試験](macos-reskia-sequence-2026-11-29.md)

表示時は `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1`。試験は素材と `--ui-settings` を各回の作業コピーへ複製して `--open`。日本語900 pt・2×でVelocityを先に表示し、Treeの `EditPosition.sgp` を展開して文書を開いた。画面 `baseline-ja-2x/edit-position.png`（SHA-256 `486fe7447088b9785889ea5fc864d611d960056098c3053ea8b4707e3aff4cfe`）、AX、モニターJSONと通常ログを採取した。起点は0 tick、倍率0.375、横オフセット0。全音符を選択して削除・保存、Undoで入力SGP、Redoで編集済みSGP `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351` へ戻ることを再確認した。先行候補の通常ログは134回・209描画名。短命な面と診断・強制失敗は台帳各行の元記録で照合する。[先行候補のHelp・印刷とProperties](macos-reskia-properties-help-release-2026-11-30.md) · [横・縦の更新計時](macos-reskia-wave-controls-integration-2026-11-30.md#横timelineの再生スクロールズーム) · [縦とIME](macos-reskia-vertical-ime-integration-2026-11-30.md)

静的調査はアプリソースの描画・文字・画像・埋め込みの参照1196行、切替索引20行と、先行実行ファイルの `Graphics`・`Font`・`ComponentPeer`・`CoreGraphicsContext`・`NSViewComponent`・`GenericAudioProcessorEditor` に一致したシンボル498行を採取した。重複を含む参照索引であり、退役の単位は表示状態からリンクまでの経路。動的依存は `otool -L` を別に保存した。固定Reskia用ソースは `b7e15639ead362c657bc63224b20539c536ae0b5`。Releaseを専用外部ビルドディレクトリに構成し、元のコードのReskia有効構成で159件のCTestを実行した。今回のMacにオンラインの物理ディスプレイはEV2785の1台。異なる倍率の物理画面間移動を受け入れるには2台目が必要。[アプリのリンク元](../../apps/desktop/CMakeLists.txt) · [外部ディスクでのビルド](external-storage.md)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。 `baseline-{hashes,signature,architectures,otool,juce-symbols,materials,ctest}.*`、`source-rendering-uses.txt`、`source-routing.txt`、`displays.txt`、`baseline-ja-2x/`。ビルド先は同ディスクの `build/juce-retirement.ve8TlH/`。試作前のGUIリンクが残る証拠として保存する。

段階2途中の候補 `d0b4c45d…` でも `current-static-audit/` にアプリのコンパイルコマンド、未stripシンボル、動的依存、バンドルのMach-O一覧を採取した。実際のリンクコマンドを同じビルドのオブジェクトから別ファイルへ再実行し、`desktop.linkmap` を取得した。リンクマップは再実行側のUUIDで保存し、署名前と展開済みの実行ファイルのUUIDが一致することを別に照合した。この時点のアプリコンパイルには `juce_graphics` 18ソース、`juce_gui_basics` 5ソース、`juce_gui_extra` 1ソースがある。ソース数はリンク元の調査に使い、退役する表示状態の数とは区別する。バンドルの実行可能Mach-Oは本体と `libreskia.dylib`。最終候補ではリンク時のマップと展開実機の対応を再採取する。

Tree入力試作 `09eff097…` で同じ調査を再実行した。証拠は `latest-static-audit/`。署名前と展開試作のUUIDは `257B670F-2096-3437-B28C-225BD6DE4637` で一致した。バンドルには本体と `libreskia.dylib` の2本があり、本体は前述の3つのJUCE GUIモジュールを静的に含む。独立ラスタの9オブジェクトと専用テストの1オブジェクトにはJUCEヘッダーへの依存がない。`renderer-compile-deps.txt` にヘッダー依存、`desktop.linkmap` にアプリ側のリンク元、`signed-candidate.otool.txt` に動的依存を保存した。

警告ボタンを直接描画する試作 `4beb75bfeb13ad2ce5e310ee50f07ca157245161d4cd1b57845edb518f5b6341` では、展開前後のarm64 UUID `BD3D7DFE-0AEA-3ED0-9AC9-8AF59717E962` を照合した。アドホック署名済みZIPのSHA-256は `0e64754dd055bd793c12d6ad7114df6a01b472c2b8c4d6eb641b0bc14a376adb`。`warning-button-static-audit/` にコンパイル依存、未stripのシンボル、再リンクのマップと別途採取した `otool -L` を保存した。アプリに取り込むJUCEのソースは `juce_graphics` 18、`juce_gui_basics` 5、`juce_gui_extra` 1、GUI付き `juce_audio_processors` 1。独立ラスタターゲットの11オブジェクトと専用テスト1オブジェクトではJUCEヘッダーへの推移依存が0件で、専用テストのリンクコマンドにもJUCEは含まれなかった。全160 CTestが成功した。試作の段階別の実機結果を配布判定から分けて記録する。
