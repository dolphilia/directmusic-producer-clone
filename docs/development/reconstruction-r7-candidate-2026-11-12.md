# R7の統合検証に使う最初のRelease候補

2026-11-12（日本時間）。`macos-release` presetを新規の `build/r7-release` に構成した。Apple Silicon、macOS 15.6.1、Apple Clang 17、CMake 4.0.1を使用した。JUCEはGitの固定値 `d60b7a78030661574a615b586d9325ba7a7fa7dd` と作業ツリーのHEADが一致した。クリーンビルドとCTest 143件が成功した。[ビルドと環境の記録](../../local/evidence/r7-release/)

ビルド出力の `.app` は厳密なバンドル署名検査でリソースの署名を確認できなかった。検証用コピー `build/r7-release/candidate/DirectMusic Producer.app` にローカルのアドホック署名を行い、`codesign --verify --strict` が成功した。以降は検証に使うコピーのバイナリハッシュを記録する。[候補バイナリのSHA-256](../../local/evidence/r7-release/signed.sha256) · [署名検査](../../local/evidence/r7-release/sign.log)

S3の作業用Projectを候補で開き、48 kHz／256 framesのMacBook Pro内蔵出力でDLSとWaveの発音、Stop、再演奏を確認した。1回目はDLS 15,719／Wave 4,623 frames。再演奏後の累計はDLS 31,438／Wave 10,014 frames。両方のStop後のpeakは0で、Projectと素材5件のSHA-256は一致した。既定出力での初回試行では、最初のStopまでにWaveの発音区間を測れず診断が失敗した。内蔵出力を指定して再試行した。音響録音・聴取と物理MIDIは未確認。[基準出力の結果](../../local/evidence/r7-release/core-audio.json) · [既定出力の結果](../../local/evidence/r7-release/core-audio-default-device.json)

次は同じ候補でS1・S2の9段表示と文書・演奏操作を照合し、S3〜S6の保存・別起動・復旧へ進む。確認した画面と保存値、出力、原版との差を対応表に記録する。制作を妨げる差を修正した場合は候補を更新し、該当ケースと共通操作を再検証する。[最終Releaseの照合順](../plans/original-gui-fidelity-plan.md#最終releaseの照合順)
