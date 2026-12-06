# 外部ディスクを使ったmacOS開発

内部ディスクのチェックアウトには、ソース、Git管理対象、日常的に参照するケースの索引・受入記録・代表資料を置く。ビルドと検証の作業ファイルはRTL9210B-CG、完了した検証資料・旧ビルド・配布候補はCT2000X8に置く。受入済みの大容量証拠は、CT2000X8に保管してローカルのケースディレクトリから参照できる。

| 場所 | 用途 |
| --- | --- |
| `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/` | CMakeのビルド先。通常のReleaseは `macos-release/` を再利用し、クリーンビルドや異なる構成が必要な場合は別のサブディレクトリを使う。 |
| `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/` | 比較用Projectの作業コピー、再試験用アプリ、試験用の設定・ログ、Gitから展開した比較資料、WAV・SMF・画像の採取。採用した入出力と検証条件はケースの資料に残す。 |
| `/Volumes/CT2000X8/directmusic-producer-clone/archive/` | 完了済みの比較資料、過去のビルド、配布候補の保存。移動時の日付ごとに移動元の相対パスを保つ。 |
| `/private/tmp` | 短時間の一時作業。使用後に作成したファイルとディレクトリを削除する。 |

短時間の調査やコマンド処理で `/private/tmp` を使うときは、作業ごとに一時ディレクトリを作る。続けて使うファイルはRTL9210B-CGへ、完了した資料はCT2000X8へ移し、使用後に自分の作業で作成した一時ファイルとディレクトリを削除する。

## RTL9210B-CGでビルドする

チェックアウトのルートで実行する。まず `df -h . /Volumes/RTL9210B-CG` でローカルと作業用ディスクの空き容量を確認する。作業領域の作成前には、その既存の親の実際のマウント先を `df -P` で確認する。既存のCMakeキャッシュは `CMAKE_HOME_DIRECTORY` を確認し、別のチェックアウトを指す場合は専用の空ディレクトリを選ぶ。以下のコマンドは、ビルド先があればその実体、なければその親が目的のマウント上にあり、書き込める場合に構成へ進む。[通常の開発手順](building.md)

```bash
volume=/Volumes/RTL9210B-CG
work="$volume/directmusic-producer-clone"
build_dir="$work/build/macos-release"
mount_check_dir="$work/build"
if test -e "$build_dir" || test -L "$build_dir"; then
    mount_check_dir="$build_dir"
fi

df -P "$mount_check_dir" | awk -v volume="$volume" 'NR == 2 && $NF == volume { found = 1 } END { exit !found }' &&
    test -d "$mount_check_dir" && test -w "$mount_check_dir" &&
    cmake --preset macos-release -B "$build_dir" &&
    cmake --build "$build_dir" --parallel 4 &&
    ctest --test-dir "$build_dir" --output-on-failure --no-tests=error
```

構成、ビルド、CTestには同じ `build_dir` を渡す。Releaseアプリはその配下の `apps/desktop/producer_desktop_artefacts/Release/DirectMusic Producer.app` に生成される。CMakeキャッシュは構成時の絶対パスを含むため、ビルド先を変更する場合は新しい出力先で改めて構成する。通常の増分ビルドで更新する前に、再試験に必要な旧候補はケースの作業領域へコピーしてハッシュを記録する。

WGUIのケース別の作業コピーはRTL9210B-CG上の `scratch/`、WGUI-17-01の専用ビルドは `build/` で扱う。ケースの進め方と受入条件は現行計画を参照する。[現行計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#4-1ケースの進め方)

## CT2000X8の保管資料を参照する

2026-11-20に旧UIF資料と過去のビルド108件、合計約62.6 GiBを `archive/2026-11-20/` へ移動した。`local/evidence/ui-fidelity`、`build/wgui-06-01`、`build/wgui-07-01` などの採取時のパスからは、CT2000X8のマウント後にシンボリックリンクでたどれる。`local/evidence/wgui-5a6974aa` の前回の統合受入資料と `local/evidence/wgui-9ceedcdd` の今回の比較資料・索引はローカルに置いている。当時の候補を再試験する場合は、リンク先のアプリ一式をRTL9210B-CGの作業領域へ複製して、記録のハッシュと照合する。

保管するProjectは参照素材と同じ相対配置で、候補アプリはバンドル一式で扱う。CT2000X8のマウント先・空き容量・書込みを確認し、`archive/<日付>/` にコピーする。ローカルの資料はチェックアウトから、RTL9210B-CGの作業資料は同ディスクの `directmusic-producer-clone/` からの相対パスを保つ。バンドルの属性とシンボリックリンクを維持し、コピー後にSHA-256とリンクの参照先を照合する。保管先の既存資料と衝突する場合は別の保管先を使う。

RTL9210B-CGで採取した大容量証拠はCT2000X8へ直接コピーし、照合後にローカルのケースディレクトリからリンクできる。照合後に元のコピーを取り除く場合は、既存記録が参照する元パスにリンクを残す。元の絶対パス・保管先・照合結果を `local/external-storage/` の移動一覧に記録する。過去の実施記録には採取時のパスとハッシュを残す。ケースの図索引・ハッシュ・検証結果・再現手順はローカルのケースディレクトリに置く。保管先を外している間もそれらの記録を参照でき、収録や候補の実体が必要なときは保管先をマウントしてたどる。

保管したProjectで再試験する場合は、一式をRTL9210B-CGのケース別作業領域へコピーし、素材参照とハッシュを確認してから開く。保存済みの記録が実パスからリポジトリルートを求める場合や、過去のCMakeキャッシュを使う場合は、対象の保管ディレクトリを元の場所に戻して実行する。この場合は保管先からコピーして内容を確認し、元のパスにあるシンボリックリンクをそのコピーに置き換える。保管側の `manifests/` に通常ファイルのSHA-256とサイズ、シンボリックリンクの参照先を記録している。[移動一覧](../../local/external-storage/moves-2026-11-20.jsonl)

2026-12-02の整理では、RTL9210B-CGの過去の検証資料とビルドを `archive/2026-12-02/` に保管した。資料や候補アプリは採取時のパスからCT2000X8へのリンクで参照できる。過去のRust試験用ビルドの一部は `build/*.tar.zst` に圧縮した。再試験する場合は `/usr/bin/tar --zstd -xpf ファイル名 -C 展開先` でRTL9210B-CG上の作業領域に展開する。保存されたCMakeキャッシュが元の絶対パスを必要とする場合は元の場所へ展開するか、作業領域で構成し直す。圧縮分は展開して元データとSHA-256を照合した。保管先と個別の照合結果は一覧から参照できる。[仕分け一覧](../../local/external-storage/storage-plan-2026-12-02.jsonl) · [実行記録](../../local/external-storage/moves-2026-12-02.jsonl)

同日の内部ディスク整理で、チェックアウトの `build/macos-debug` と `build/macos-release` をRTL9210B-CGの `build/internal-checkout/` に接続した。このチェックアウトでは、ディスクをマウントした状態で通常のCMakeプリセットを実行すると、その作業領域に出力する。直近のJUCE描画退役の採取データはRTL9210B-CGの `scratch/internal-checkout/local/` に移した。完了ケースの大容量メディアと旧ビルドはCT2000X8の `archive/2026-12-02-internal-disk/checkout/` に、WGUIの連続撮影・収録は同じ日付の `capture-sets/` に、`/private/tmp` から保管した調査資料は `private/tmp/` に置いた。ケースの索引、入力と小容量の代表資料はチェックアウトに残した。旧チェックアウトの絶対パスを含むDebug／Releaseの旧成果物は、保管先の `checkout/build/` から参照する。[仕分け一覧](../../local/external-storage/storage-plan-internal-2026-12-02.jsonl) · [実行記録](../../local/external-storage/moves-internal-2026-12-02.jsonl)

2026-12-05に、12月3日の受入台帳に載る配布候補の署名済みアプリとZIPをCT2000X8の保管先と照合し、206件の元パスを同じ保管先へのリンクに置き換えた。通常ファイルのSHA-256とモード、シンボリックリンクの参照先、バンドルの署名を確認し、RTL9210B-CGの作業領域を約15.78 GiB確保した。検証ログ、ハッシュと新規展開先は採取時のディレクトリから参照できる。[切替先と照合結果](../../local/external-storage/juce-retirement-archive-links-2026-12-05.jsonl)

同日、単一Track Group、Parameter Object、共用Flagsの受入後にアプリとZIPの重複6件を同じ方法で照合し、元パスに保管先へのリンクを置いて約507 MBを確保した。12月4日以降の受入台帳では156件、Chord TrackのKey受入後の追加照合では92件をリンクへ切り替えた。照合したコピーはそれぞれ約12.02 GiBと7.08 GiBだった。

Pattern Curveの受入中に、旧比較候補20件の署名済みアプリとZIPをCT2000X8に保管し、40件の元パスをリンクに切り替えた。SHA-256、モード、リンク参照先と署名を照合し、作業領域を約3.15 GiB確保した。[移動と照合結果](../../local/external-storage/juce-retirement-pattern-curve-archive-links-2026-12-05.jsonl)

同日の保管済み候補に含まれる監査用の再リンク実行ファイル46件も、SHA-256とモードを照合した上で元パスをリンクに切り替え、約1.41 GiBを確保した。[監査用ファイルの照合](../../local/external-storage/juce-retirement-audit-archive-links-2026-12-05.jsonl)

Chord Inversionの受入時に、署名済みアプリとZIPの旧コピー28件をCT2000X8へ照合保管して元パスをリンクに切り替え、約2.21 GiBを確保した。[旧候補の移動と照合](../../local/external-storage/juce-retirement-chord-inversion-archive-links-2026-12-05.jsonl)

BandとWave Infoの受入時に、12月5日の受入台帳にあるアプリとZIPの旧コピー62件をCT2000X8の既存保管先と照合し、元パスをリンクに切り替えた。SHA-256、モード、リンク参照先とアプリの署名を確認し、約5.20 GBを確保した。新規展開バンドルは作業領域に保持した。[旧候補の照合結果](../../local/external-storage/juce-retirement-existing-package-archive-links-2026-12-05.jsonl)

Wave Sampleの検証時に、12月3日の完了ケースの新規展開バンドル35件を既存保管先と照合して元パスからのリンクに切り替え、約3.78 GBを確保した。SHA-256、モード、バンドル内のリンク参照先と署名を確認した。[旧展開バンドルの照合](../../local/external-storage/juce-retirement-old-expanded-archive-links-2026-12-05.jsonl)

DLS Regionの検証時に、12月5日の受入台帳にある展開バンドル53件をCT2000X8の保管先と照合して元パスからのリンクに切り替え、約5.89 GBを確保した。SHA-256、モード、リンク参照先と署名を確認した。[展開バンドルの照合](../../local/external-storage/juce-retirement-recent-expanded-archive-links-2026-12-05.jsonl)

Pattern Trackの検証時に、受入台帳にある旧ZIPとアプリ130件をCT2000X8の既存保管先と照合し、元パスからのリンクに切り替えた。SHA-256、モード、リンク参照先と署名を確認して、約12.04 GBを確保した。[旧候補の照合](../../local/external-storage/juce-retirement-additional-archive-links-2026-12-05.jsonl)

補助Propertiesの検証時に、受入済みの旧候補6件の候補フォルダーをCT2000X8の保管先と照合し、元パスからたどれるリンクに切り替えて約2.10 GBを確保した。通常ファイルのSHA-256、モード、リンク参照先と展開アプリの署名を確認した。[候補フォルダーの照合](../../local/external-storage/juce-retirement-recent-signed-package-links-2026-12-05.jsonl)

浮動Properties共用窓と独立Timelineの検証時に、旧候補7件のフォルダーをCT2000X8へ保管し、元パスからたどれるリンクに切り替えて約2.46 GBを確保した。SHA-256、モード、リンク参照先と署名を確認した。[中間候補の照合](../../local/external-storage/juce-retirement-intermediate-package-links-2026-12-05.jsonl)

横Timelineの再計測前に、DLS Region、名前欄とMute、補助Properties、子文書の先行候補の5フォルダーを同様に照合保管して約1.11 GBを確保した。[受入済み候補の照合](../../local/external-storage/juce-retirement-final-pane-package-links-2026-12-05.jsonl)

音声書き出しの候補を構成する前に、作業ディスクの空きが約922 MiBになった。先行候補の8フォルダーを照合保管し、約1.60 GB分を元のパスからのリンクに切り替えた。[先行候補の照合](../../local/external-storage/juce-retirement-retired-host-package-links-2026-12-05.jsonl)

横Timeline、主窓とラベルの検証後、旧候補24件を照合保管し、約5.61 GB分を元のパスからたどれるリンクに切り替えた。SHA-256、モード、リンク参照先と展開アプリの署名を確認した。[Timelineとメニュー](../../local/external-storage/juce-retirement-timeline-menu-package-links-2026-12-05.jsonl) · [ラベル検証時の候補](../../local/external-storage/juce-retirement-caption-stage-package-links-2026-12-05.jsonl) · [ツールバー検証時の候補](../../local/external-storage/juce-retirement-toolbar-stage-package-links-2026-12-05.jsonl)

ドック配置の検証時に、旧候補14件のフォルダーを同じ手順で照合保管し、約4.34 GB分を元のパスからたどれるリンクに切り替えた。[ドック配置の検証時に保管した候補](../../local/external-storage/juce-retirement-toolbar-check-package-links-2026-12-05.jsonl)

作業領域の背面を検証する前に、主窓配置、Project Tree、横Timelineと文字の候補4件を照合保管し、約1.40 GB分を元のパスからたどれるリンクに切り替えた。[作業領域の検証時に保管した候補](../../local/external-storage/juce-retirement-workspace-check-package-links-2026-12-05.jsonl)

共有子文書の外枠と、比較に使った作業領域・主窓の候補3件を照合保管し、約0.99 GB分を元のパスからたどれるリンクに切り替えた。[作業領域と主窓の候補](../../local/external-storage/juce-retirement-workspace-candidates-package-links-2026-12-05.jsonl)

2026-12-06の容量整理では、過去のC・Rustビルド6件をCT2000X8へ移し、Project TreeとHelpの署名済み候補2件を既存の保管先と照合した。通常ファイル16,625件のSHA-256、モードとリンク参照先、候補アプリ2件の署名を確認し、8件の元パスから保管先をたどれるようにした。並行したRemlの中間オブジェクト整理も含め、計測時点でRTL9210B-CGの空きは937 MiBから159.23 GiBに増えた。[移動と照合の台帳](../../local/external-storage/moves-storage-recovery-2026-12-06.jsonl) · [容量の計測](../../local/external-storage/storage-recovery-capacity-2026-12-06.txt)

続いて同日、`scratch/internal-checkout/local/juce-retirement-dec01` の過去の検証フォルダ780件を照合保管した。91件はCT2000X8の既存保管先を再利用し、689件の新規コピーとチェックサム一覧は `archive/2026-12-06/bulk-scratch-retirement/` に置いた。通常ファイル229,636件のSHA-256とモード、シンボリックリンクの参照先、候補アプリ394件の署名を確認した。元のパスから保管先へたどれる。最近更新された資料や素材リンク、長いパスの試験条件がある6件と、作業再開用の鍵盤・音響検証は作業ディスクに保持した。対象フォルダは143.08 GiBから6.90 GiBに縮小し、整理後のプロジェクト全体は27.97 GiBだった。[移動・照合・保持の台帳](../../local/external-storage/juce-retirement-scratch-bulk-2026-12-06.jsonl) · [容量の計測](../../local/external-storage/juce-retirement-scratch-bulk-capacity-2026-12-06.txt)

同日、同じフォルダに残っていた過去の検証資料536件を追加で整理した。保管先はCT2000X8の `archive/2026-12-06/scratch-followup/` で、通常ファイル179,021件のSHA-256とモード、シンボリックリンクの参照先、候補アプリ5件の署名を照合した。旧パスから保管先をたどれる。Waveの検証素材リンクや長いパスの試験データを含むケースでは、移動できるアプリ・ZIP・試験結果を個別に保管した。再開用のキーボードと音響の試験データ、標準・比較ビルドはRTL9210B-CGに保持した。対象フォルダは7.17 GiBから1.49 GiB、プロジェクト全体は28.24 GiBから22.56 GiBに減った。[移動・照合の台帳](../../local/external-storage/juce-retirement-scratch-followup-2026-12-06.jsonl) · [容量の計測](../../local/external-storage/juce-retirement-scratch-followup-capacity-2026-12-06.txt)
