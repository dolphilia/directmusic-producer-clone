# BandとSequenceからHALion 7の音色を選ぶ

2026-12-07。macOS arm64 Release、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206。標準音源にHALion 7を使用したProjectで確認した。[標準音源の計画](../plans/macos-halion-default-synthesizer-plan.md)

## 音色ブラウザーとProject

BandとSequenceの `Choose Instrument` に `HALion Programs…` を追加した。共通ブラウザーで、名前・ライブラリ・分類の検索と、種別、Category／Sub Category、Style／Sub Styleの絞り込みを使える。MediaBayの索引は読み取り専用で扱う。選択は対象PChannelのBandに対する1回の編集として記録する。Sequence側は編集位置とトラックグループが該当するBandを対象にする。[共通ブラウザー](../../apps/desktop/src/editors/HalionProgramBrowser_mac.mm) · [音色目録](../../apps/desktop/src/playback/HalionPresetCatalog.cpp)

工場音色の名前、ライブラリ、MediaBayの識別子、ローカルの単体音色のパスをBandの `hpgr` に保存する。従来の数値パッチも保持する。GM 1〜128の表示番号をMIDI値0〜127に変換し、GMキットは打楽器フラグを設定する。LayerとMultiは表示種別を持ち、PChannelに適用できるのはProgram。Multiは全体状態としてPlug-in Instrumentsから扱う。[Band拡張の書き込みと読み込み](../../modules/formats/src/band.cpp) · [GMとドラムキットの変換](../../apps/desktop/src/editors/BandInstruments.cpp)

HALion 7の工場音色とローカルの単体ファイルは、B1のLuaからProgram Tableに読み込む。各演奏スロットに交互に使える2行を確保し、サンプルの読込とスロットへの割当が成功した後でホストが応答を受ける。ローカルファイルは公開VST3のプリセット形式に従ってProgram用の `Prog` を検査し、HALionへ渡す。Sonic 7で試したEdit Controllerの経路は第6段階で扱う。[ローダー](../../apps/desktop/assets/HalionLoader.lua) · [要求と結果処理](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [両製品のVST3 SDK検証](halion-vst3-sdk-juce-2026-12-07.md)

## Releaseでの確認

- Sequenceで `All Bars`（Model C）をPChannel 1、Bandで `HALion Solo Analog.vstpreset` をPChannel 2に割り当てた。Bandの取消しとUndo／Redo、同じファイルを選択済みとして表示することを確認した。Project保存後に独立したプロセスから開き、2音色のBand参照を読み戻した。
- `GM` フィルターに135件を確認した。Bandで `[GM 129] Stereo GM Kit` をPChannel 10、`[GM 001] Acoustic Grand Piano` をPChannel 1に指定し、名前と参照を保存した。PChannel 10のMIDIノート36だけを残した別起動のWAVで、予定位置48,000フレームに対し48,002フレームから信号を確認した。絶対ピークは12,112 LSB。
- Category `Piano`、Sub Category `A. Piano`、検索語 `[GM 001]` を組み合わせると1件になった。Style `Electronica/Dance`、Sub Style `Funky House`、検索語 `Bounce House 01` で1件になった。同名の `Big Hybrid String` はHALion SonicとHALion 4 Factory Contentの2行を表示した。分類のないローカル音色も名前で検索できた。
- 48 kHzのCore Audio callbackで保存後の `All Bars` と `HALion Solo Analog` を含むProjectを再生した。スピーカー出力のcallbackピークは0.33107、内蔵SoundFontとDLSのサンプルフレームは0。物理出力の録音・聴取は未実施。
- 別プロセスで0〜3,072 tickのWAVを出力した。48 kHz、16 bit、ステレオで96,000フレーム。既定のGMピアノを使う対照から、発音区間の波形が変更したPChannel 1と2で変わった。比較用にPChannel 3だけを残すと、絶対値8 LSBを超えた最初のフレームは両方とも48,035。全PCMの最大差は1 LSB、差のRMSは0.081 LSBだった。
- VST3 SDKの独立ホストで `All Bars` はA16にロードでき、PCMのピークは左0.31699、右0.30107。ローカルの `HALion Solo Analog` はA2にロードでき、左右のピークは0.25140。製品内と同じLuaを保存したプリセットで試した。
- 作業コピーで単体ファイルの参照先だけを欠落させると、音色名を示す診断が出て書き出しを中止した。ProjectとBandのSHA-256はその時点で保持された。ブラウザーには `Missing` と表示された。全体のMultiを単体ファイルとして選ぶと案内が出て、編集は確定しなかった。元の単体ファイルを選び直して保存し、別起動でのWAV出力を確認した。索引上で種別欄が空の `General MIDI Multi` も、URIの `/Multi/` で分類して表示できた。
- Releaseの全CTest 161件が通過した。Bandの回帰試験では従来の音色とパンを保持したまま、Unicodeを含む工場音色とローカルファイル参照を保存・復元した。[Bandの回帰試験](../../tests/band_tests.cpp)

Project、WAV、Core Audioの診断、ビルドと試験結果を含む38点をCT2000X8に保管し、作業コピーとのSHA-256を照合した。[検証資料](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-band-program-browser-2026-12-07.18DZRUOm) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-band-program-browser-2026-12-07.18DZRUOm/SHA256SUMS)

## 次の段階へ引き継ぐこと

現方式はPlayまたは範囲WAVの実行時に、その開始位置で必要な名前付きProgramを準備する。Projectを開いた直後の先読み、時間指定Bandと演奏中の境界切替は第4段階で扱う。開発中の旧ローダーで保存したHALionの全体状態を使う場合は、標準音源を一度切り替えて現ローダーを初期化する必要がある。任意のMultiに差し替えた場合も、対応するロード用Programを失うとBandの音色要求を受けられない。
