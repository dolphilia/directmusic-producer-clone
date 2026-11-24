# UIF-05-33 Waveループの保存と単独試聴

## 原版の観測

O。Fileには `Save SfxCow.wvp` と `Save SfxCow.wvp As...` が並ぶ。保存後は元のPCM、形式、GUIDが一致した。Play From Startで緑と青のループ線の間を黒い位置線が動き、同じ位置のTransportボタンがStop Immediatelyになる。Stop Immediatelyを押すと黒い位置線が消え、ループ端は残る。原版の録音では元のPCMの長さを超えてループ音が続いた。[保存メニュー](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-18-wave-save-menu.jpg) · [単独試聴中](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-20-document-loop-play.jpg) · [停止後](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-21-document-stop.jpg)

## macOS Release版の照合

L。Fileの対象がWaveの場合は保存項目にファイル名を表示した。試験用コピーの通常幅で、UIF-05-32の合成PCMを使って21,838〜33,055のForwardループを設定し、Fileの `Save SfxCow.wvp` で保存した。RIFF長とWSMPのループ件数・レコードだけが変わり、PCM、形式、GUID、PRO、SGPは全バイト一致した。保存後はWVPの未保存印が消え、Projectの未保存印は残った。終了時は試験用Projectの変更を破棄し、同じWVPを別プロセスで開いてStart 21,838、End 33,055、Length 11,218、Forwardを確認した。Fileの項目順、Macのショートカット、Projectの未保存表示には差が残る。[保存メニューの再現](../../local/evidence/ui-fidelity/UIF-05-33/main-save-menu-reopen.jpg) · [別起動での保存値](../../local/evidence/ui-fidelity/UIF-05-33/reopen-properties.jpg)

L。Waveを単独試聴する再生系の位置を読み、黒い位置線を描画した。ソースのForwardループを、停止まで続くClock Timeの反復に接続した。位置と反復の境界は出力デバイスのサンプル境界に揃う。両幅で同じ保存版を開き、2枚の試聴画像で黒い位置線が移動し、Stop Immediately後は黒い線だけが消えることを確認した。両幅とも表示倍率は1:64で、緑と青の線は停止後も残った。[試聴と位置取得](../../apps/desktop/src/Main.cpp#L3784) · [1280 ptの試聴中](../../local/evidence/ui-fidelity/UIF-05-33/main-playing-overview.jpg) · [900 ptの試聴中](../../local/evidence/ui-fidelity/UIF-05-33/narrow-final-playing-late.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-05-33/narrow-stopped-overview.jpg)

L。Macのアプリ内WAV収録で両幅の信号を比較した。元の44.1 kHzのPCMは約1.448秒。保存版の単独試聴は48 kHzで手動停止まで7.221／4.800秒続き、反復周期12,210フレーム、左右の一致、停止後の無音を確認した。各5,000フレームを元PCMから独立計算し、最大誤差は両幅とも0 LSBだった。初回の900 pt試行では子窓が復元サイズで選択終点が32,859になった。この試行でも保存と反復を確認し、通常幅の保存版を900 ptで再収録して同じ端点で照合した。Core Audioの出力をアプリ内で収録し、原版PCMとの比較と音響録音・聴取は未実施。[通常幅の収録](../../local/evidence/ui-fidelity/UIF-05-33/main-audition.wav) · [狭幅の同一保存版の収録](../../local/evidence/ui-fidelity/UIF-05-33/narrow-final-audition.wav) · [RIFF・PCM・位置線の検証結果](../../local/evidence/ui-fidelity/UIF-05-33/verification.json)

WVPの保存、単独試聴中の反復と位置線、停止後の表示を受入。Release CTest 145件成功。次は既存のClock Time項目へのループ値の反映を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-33/ctest-release.log)
