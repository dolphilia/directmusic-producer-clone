# R4 Wave のストリーミング

Wave 文書の `Sample / Loop` から `Streaming...` を開き、Static／Streaming、先読み時間、Preroll を選んで保存する。Wave Track の `Stream this event` は、その配置にストリーミングを指定する。`Apply Placement` で確定し、Undo／Redo と Project 保存に含める。

## 形式と演奏

- **D／L**。Wave の `wavh` に100 ns単位の `rtReadAhead` と `STREAMING`、`NOPREROLL` を保存する。配置では `waih` の `STREAMING` を使う。他のビットと拡張データ、pad を保持する。明示設定がない通常の WAV は5秒を超えると先読み500 msでストリーミングする。Producer Wave への取込時もその設定を保持する。[Wave ヘッダー](https://documentation.help/DirectMusic/dmusiowaveheader.htm)・[Wave イベントヘッダー](https://documentation.help/DirectMusic/dmusiowaveitemheader.htm)・[DirectMusic の WAV 再生](https://documentation.help/DirectMusic/wavbasedsegments.htm)・[旧 Windows の Wave 文書](../../legacy/windows/src/producer/wave_document.cpp)
- **I**。8／16-bit、mono／stereo の PCM を、再生計画の準備時に一時ファイルへ複製する。編集中のデータと参照先の保存版を、再生や書き出しの開始時点で固定する。共有ワーカーが4096フレーム単位で先読みし、先読み量を1〜16ページに丸める。キャッシュは参照した Wave ごとに最大163,840フレーム。再生開始・途中開始・ループ用のページを事前に読む。`Load on demand` を選んだ場合は、再生中の要求で読み始める。
- **I**。Core Audio callback はキャッシュ済み PCM を読み、未到着のフレームは無音のまま位置を進める。`--monitor-probe` の `waveStreamMisses` はこの欠落を Wave voice ごとに数える。範囲 WAV の書き出しはバックグラウンドで必要なページを待ち、読込エラー時は出力先を更新しない。
- Wave 文書の RIFF 読込と波形編集は従来どおり全体をメモリに読み込む。64 MiB の RIFF 上限が適用される。DLS サンプラーはメモリ上の PCM を使用する。多数の Wave の同時ストリーミングと、`Load on demand` の発音開始時の欠落量は今回の実機確認範囲外。

## macOS での確認

- macOS 15.6.1／arm64。Debug／Release の CTest 各121件、core ASan／UBSan 120件が成功した。`transport_wave_streaming` は8-bit mono の再生開始・遠い位置からの再開、両チャンネル、callback 内のヒープ確保・解放0件を確認した。`wave_streaming` はヘッダーと配置の設定、履歴・復元、No Preroll 後の非同期読込、16-bit stereo のピッチ補間とループを含む途中区間 WAV をメモリ再生版と全バイト照合した。
- Release GUI で12秒の Wave を Streaming に変更して保存し、別プロセスで同じ設定を確認した。48 kHz の実 Core Audio callback で、ソースの1秒地点から PCM ループをまたぐ再生を2回行った。各576,000発音フレーム、読み込み待ちによる欠落0件で、終端後の出力は無音だった。
- Release GUI で書き出した14秒の WAV は、開始オフセット、ループ、終端の無音を含む672,000フレームすべてが独立計算と int16 誤差0で一致した。再読込後の書き出しとも全バイト一致した。検証用 Project、波形、ログと照合スクリプトは `local/evidence/r4-wave-streaming/` にある。音響録音・聴取は未実施。
