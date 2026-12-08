# HALionの単体ProgramをProjectと一緒に移す

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。単体ProgramをProject内から選ぶと、Bandに保存するパスを `.pro` の場所からの相対パスにする。保存前のProjectで選んだファイルは、新規文書とProjectを初めて保存する際に、保存先の配下にあるものを相対パスにする。従来の絶対パスも読み込める。[Projectのパス解決](../../modules/project/src/references.cpp) · [利用ガイド](../guides/halion/save-export.md#単体programをprojectと一緒に移す)

再生準備、音色ブラウザー、WAV書き出しで同じパス解決を使う。参照の起点は所属Projectで、SegmentやBandをサブフォルダへ分けても変わらない。別フォルダへの保存では必要な子文書を新しい保存先に作り、保存済みProjectと同じProgramへの参照を保つ。元Projectの子文書はそのまま開ける。Projectの複製では、Project配下にある相対参照の単体Programを複製先にコピーする。[保存と複製の処理](../../modules/project/src/session.cpp) · [音源準備と書き出し](../../apps/desktop/src/appearance/PluginInstruments.cpp)

## 検証結果

| 製品 | 移行した単体Program | 48 kHzのCore Audio callbackのピーク | 絶対パスとのWAV比較 |
| --- | --- | ---: | --- |
| HALion 7 | PChannel 1の `HALion Solo Analog.vstpreset` | 0.372 | 最大サンプル差1 LSB |
| HALion Sonic 7 | PChannel 16の `Sonic Organ.vstpreset` | 0.391 | 2秒と5秒の発音の主成分はともに196 Hzと261 Hz。各0.5秒区間のRMS差は1.0 LSBと3.4 LSB |

保存済みMultiを含む検証用Projectのコピーに単体Programを配置し、旧フォルダを改名して元のパスを使えなくした。移行先を別起動して再生と書き出しを確認した。WAVは各48 kHzステレオ、336,000フレーム。Sonicのオルガン区間は2回の書き出しで位相とサンプル値に差があり、音高と区間ごとの音量を照合した。Sonicの通常画面では移行先を開いた後、BandのPChannel 16に保存済みの音色名が表示された。[PCM照合と発音の記録](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-programs.ipdjisyo/verified.json) · [検証ファイルのチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-programs.ipdjisyo/SHA256SUMS)

ReleaseのCTest 162件が通過した。回帰試験には、初回保存と再読込、単独Band、サブフォルダ内のSegment、Style／Motifの所有Band、絶対パス、保存先変更とUndo、保存失敗時の巻き戻し、元フォルダを外した複製先からの解決を含めた。画面から新しいファイルを選び直して保存する追試と、欠落一覧・候補選択・再リンクは残る。[CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-programs.ipdjisyo/ctest-release.log)
