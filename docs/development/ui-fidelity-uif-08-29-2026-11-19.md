# UIF-08-29　Farm DemoでEnd後にNightを再開する

原版の図24を目視し、Farm Demo実機資料は累計26/39点。macOS Releaseの1280／900 ptで、Dawn中のEndから約8.8秒後にNightを再開し、Introと本体の再生を照合した。Intro中に終了済みのEnding名が残る表示を修正し、Script Designerでの再開を受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-29/verification.json)

## 原版と比較の範囲

O。図24は464×285 pxのFarm Demo専用窓で、ポインターはNight上にあり、Nightボタンの緑色が残る。原版本文は、Dawn中にEndを呼んだ後も5秒を過ぎて音があり、約8.8秒後にNightを再開したと記録する。再開時点でEnding本体と余韻のどちらが鳴っていたかは未計測。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[図24](../../legacy/windows/docs/analysis/original-gui/figures/farm-24-night-restart.jpg) · [原版の再開時刻](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#end-と停止後の音) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-29/reference/windows-reference.sha256)

## Intro開始時の表示

L。修正前の1280 ptでは、DawnのEndingが自然終了して余韻が鳴っている間にNightを再開できた。新しい演奏回のIntroに入っても、ステータスは `Playing BGDawn Ending` と `Script intro: BGNight` を併記した。ScriptのIntroが始まった時点で、演奏対象名とステータス行がIntroの移行先を参照するよう修正した。両幅で `Playing BGNight` と `Script intro: BGNight` を確認し、3.600秒後に同じ演奏回のNight本体へ進むとIntroの補足表示が消えた。Run 1からRun 2へ進み、再開後のElapsedは新しいIntroの先頭を基準とした。[修正前の通常幅](../../local/evidence/ui-fidelity/UIF-08-29/baseline/wide-restart-intro.txt) · [修正後の通常幅](../../local/evidence/ui-fidelity/UIF-08-29/wide-restart-intro.jpg) · [900 ptのIntro](../../local/evidence/ui-fidelity/UIF-08-29/narrow-restart-intro.jpg) · [900 ptの本体](../../local/evidence/ui-fidelity/UIF-08-29/narrow-restart-body.jpg)

## 再開区間のPCM

L。幅別に配布Projectの新しい複製を開き、Night → Predawn → Dawn → End → Nightを各ルーチン1回ずつ実行した。Endと再開のクリック要求の間隔は両幅とも約8.801秒。Core Audioの200 ms間隔の診断で、Endの要求を挟む2点からNightの発音開始までの範囲は1280 ptで8.661〜8.864秒、900 ptで8.645〜8.848秒と求まった。再開直前にはEndingの自然終了と、余韻による非ゼロ出力を別々に確認した。[900 ptの再開前診断](../../local/evidence/ui-fidelity/UIF-08-29/narrow-restart-request.json) · [実行履歴](../../local/evidence/ui-fidelity/UIF-08-29/narrow-messages.txt)

L・D。48 kHz／16-bitステレオWAVを、前ケースのNightを再開しない対照と比較した。どちらの幅でもDawn、Ending、Endingの余韻はNightを再開するフレームの直前まで対照とバイト一致した。対照は自然終了後に1.155秒の余韻があり、今回は幅ごとに0.701／0.557秒経過した時点で新しいNightに切り替わった。そのフレームから、再開後のIntro全体とNight本体の最初の1.500秒は、同じWAV内の最初のNightおよび修正前の再開とバイト一致した。既存の再生は余韻をそこで打ち切り、新しいNightへ移る。今回の変更は表示に限定した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-29/wide-night-restart.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-29/narrow-night-restart.wav) · [独立PCM照合](../../local/evidence/ui-fidelity/UIF-08-29/verify.py)

両アプリは通常終了し、各21入力ファイルのSHA-256と更新時刻を保持した。Debug／ReleaseのCTestは各147件成功。原版の押下表示、再開時の余韻、Windows録音との直接比較とスピーカー出力の録音・聴取は保留。次は図25・26のNight中のAll Stopと停止後を照合する。[Debug CTest](../../local/evidence/ui-fidelity/UIF-08-29/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-29/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
