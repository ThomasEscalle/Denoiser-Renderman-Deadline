#include "DlgHelp.h"
#include "ui_DlgHelp.h"

#include <QIcon>

DlgHelp::DlgHelp(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DlgHelp)
{
    ui->setupUi(this);

    setWindowTitle("Aide — Denoiser RenderMan / Deadline");
    setWindowIcon(QIcon("://rc/help.png"));

    connect(ui->pushButton, &QPushButton::clicked, this, &QDialog::accept);

    // ----------------------------------------------------------------
    //  Contenu HTML de l'aide
    //  Attention : Qt utilise un sous-ensemble de HTML 4 / CSS 2.1
    // ----------------------------------------------------------------
    const QString helpHtml = R"HTML(
<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.0//EN" "http://www.w3.org/TR/REC-html40/strict.dtd">
<html>
<head>
<style type="text/css">
body  { font-family:'Segoe UI'; font-size:10pt; color:#CCCCCC; margin:10px; }
h1    { font-size:13pt; font-weight:bold; color:#5DADE2; margin-top:6px; margin-bottom:6px; }
h2    { font-size:11pt; font-weight:bold; color:#85C1E9;
        margin-top:16px; margin-bottom:4px;
        border-bottom:1px solid #4A4A4A; padding-bottom:2px; }
h3    { font-size:10pt; font-weight:bold; color:#AED6F1;
        margin-top:12px; margin-bottom:3px; }
p     { margin-top:4px; margin-bottom:4px; }
ul    { margin-top:3px; margin-bottom:3px; margin-left:24px; }
li    { margin-top:3px; margin-bottom:3px; }
b     { color:#F0F0F0; }
i     { color:#AAAAAA; }
code  { font-family:Consolas; font-size:9pt; color:#CE9178; }
.tip  { color:#F9E79F; font-style:italic; margin-top:5px; margin-bottom:5px; }
.warn { color:#F1948A; }
.sect { color:#82E0AA; font-style:italic; }
</style>
</head>
<body>

<!-- ═══════════════════════════════ TITRE ═══════════════════════════════ -->
<h1>Denoiser RenderMan &mdash; Deadline</h1>
<p><i>Soumetteur de jobs de d&eacute;bruitage RenderMan vers Deadline.</i></p>
<hr/>

<!-- ══════════════════════════ VUE D'ENSEMBLE ══════════════════════════ -->
<h2>Vue d&rsquo;ensemble</h2>
<p>
Cet outil g&eacute;n&egrave;re et soumet des jobs de d&eacute;bruitage &agrave; <b>Deadline</b>
en utilisant <code>denoise_batch.exe</code> de RenderMan.
</p>
<p>
<b>Un job Deadline est cr&eacute;&eacute; par groupe d&rsquo;AOV</b>, et chaque job traite
<b>l&rsquo;int&eacute;gralit&eacute; de la s&eacute;quence</b> en une seule t&acirc;che.
</p>
<p class="tip">
&rarr; Exemple&nbsp;: si vous s&eacute;lectionnez <i>diffuse</i>, <i>specular</i> et <i>Ci</i>&nbsp;(beauty),
3 jobs seront soumis &agrave; Deadline &mdash; un par groupe.
</p>

<!-- ═══════════════════════════ PR&Eacute;REQUIS ════════════════════════════ -->
<h2>Pr&eacute;requis</h2>
<ul>
<li>
  <b>RenderMan</b> install&eacute;&nbsp;&mdash; la variable d&rsquo;environnement
  <code>RMANTREE</code> doit pointer vers le dossier d&rsquo;installation
  (ex&nbsp;: <code>C:\Program Files\Pixar\RenderManProServer-26.3\</code>).
</li>
<li>
  <b>Deadline</b> install&eacute;&nbsp;&mdash; la variable <code>DEADLINE_PATH</code>
  doit pointer vers le dossier contenant <code>deadlinecommand.exe</code>.
</li>
</ul>
<p class="warn">
Si l&rsquo;une de ces variables est absente, un avertissement s&rsquo;affiche au d&eacute;marrage
et la soumission &eacute;chouera.
</p>

<!-- ══════════════════════════ &Eacute;TAPES D&rsquo;UTILISATION ════════════════════════ -->
<h2>&Eacute;tapes d&rsquo;utilisation</h2>

<!-- ─── 1. FICHIERS ─── -->
<h3>1 &mdash; Fichiers</h3>
<ul>
<li>
  <b>Input file</b>&nbsp;: Premier fichier EXR de la s&eacute;quence
  (ex&nbsp;: <code>beauty.0001.exr</code>).
  Le glisser-d&eacute;poser est support&eacute;.<br/>
  Le nom doit contenir un padding num&eacute;rique d&rsquo;au moins 4 chiffres
  (ex&nbsp;: <code>.0001.</code>). Une fois le fichier renseign&eacute;, le bouton
  <b>Select AOVs</b> s&rsquo;active automatiquement.
</li>
<li>
  <b>Output folder</b>&nbsp;: Dossier de sortie des fichiers d&eacute;bruit&eacute;s.<br/>
  Peut &ecirc;tre un chemin <b>absolu</b> ou <b>relatif</b> au dossier du fichier source.<br/>
  Valeur par d&eacute;faut&nbsp;: <code>../denoised</code> (cr&eacute;&eacute; automatiquement s&rsquo;il n&rsquo;existe pas).
</li>
</ul>

<!-- ─── 2. PARAM&Egrave;TRES DE D&Eacute;BRUITAGE ─── -->
<h3>2 &mdash; Param&egrave;tres de d&eacute;bruitage</h3>
<ul>
<li>
  <b>Frames &mdash; All Frames</b>&nbsp;: D&eacute;tecte automatiquement toutes les frames
  en scannant le r&eacute;pertoire source &agrave; partir du fichier d&rsquo;entr&eacute;e.
  La plage min/max est calcul&eacute;e et transmise &agrave; <code>denoise_batch.exe</code>.
</li>
<li>
  <b>Frames &mdash; Frame Range</b>&nbsp;: Plage manuelle.
  Formats accept&eacute;s&nbsp;: <code>1-10</code>, <code>1,5,10</code>, <code>1-5,20-30</code>.
</li>
<li>
  <b>Cross Frames Denoising</b>&nbsp;: Active le d&eacute;bruitage inter-frames.
  Le denoiser utilise les frames voisines pour am&eacute;liorer la coh&eacute;rence temporelle.
  Recommand&eacute; pour les s&eacute;quences.
</li>
<li>
  <b>Flow</b>&nbsp;: Active le calcul de <i>flot optique</i> pour un meilleur suivi
  des mouvements entre frames.
</li>
<li>
  <b>Asymmetry</b>&nbsp;: Contr&ocirc;le l&rsquo;intensit&eacute; du d&eacute;bruitage.<br/>
  <code>0</code>&nbsp;= qualit&eacute; maximale (d&eacute;bruitage fort).<br/>
  Valeurs &eacute;lev&eacute;es&nbsp;= d&eacute;bruitage plus doux (grain conserv&eacute;).
</li>
<li>
  <b>Select AOVs</b>&nbsp;: Ouvre la liste des canaux disponibles dans le fichier EXR.
  Cochez les AOVs &agrave; d&eacute;bruiter. Le fichier EXR est analys&eacute; pour lister
  les canaux pr&eacute;sents.
</li>
</ul>

<!-- ─── 3. ORGANISATION DES JOBS ─── -->
<h3>3 &mdash; Organisation des jobs par AOV</h3>
<p>
Les AOVs s&eacute;lectionn&eacute;s sont automatiquement class&eacute;s en 5 cat&eacute;gories.
<b>Un job Deadline est soumis par cat&eacute;gorie pr&eacute;sente</b>,
et couvre l&rsquo;int&eacute;gralit&eacute; de la s&eacute;quence&nbsp;:
</p>
<ul>
<li><b>Alpha</b>&nbsp;&nbsp;&nbsp;: canaux dont le nom contient <i>alpha</i>, <i>opacity</i>, <i>transmission</i>, ou exactement &laquo;&nbsp;a&nbsp;&raquo;</li>
<li><b>Diffuse</b>&nbsp;&nbsp;: canaux contenant <i>diffuse</i> ou <i>subsurface</i></li>
<li><b>Specular</b>&nbsp;: canaux contenant <i>specular</i></li>
<li><b>Normal</b>&nbsp;&nbsp;&nbsp;: canaux contenant <i>normal</i></li>
<li><b>Beauty</b>&nbsp;&nbsp;&nbsp;: tous les autres canaux (ex&nbsp;: <i>Ci</i>, <i>rgba</i>, <i>combined</i>&hellip;)</li>
</ul>
<p>
Un fichier de configuration JSON (<code>_SETTINGS.json</code>) est g&eacute;n&eacute;r&eacute; dans le
dossier de sortie. Il contient tous les param&egrave;tres transmis &agrave;
<code>denoise_batch.exe</code> (chemins, AOVs, plage de frames, asymm&eacute;trie&hellip;).
</p>

<!-- ─── 4. PARAM&Egrave;TRES DEADLINE ─── -->
<h3>4 &mdash; Param&egrave;tres Deadline</h3>
<ul>
<li><b>Job name</b>&nbsp;: Nom du job dans Deadline (<b>obligatoire</b>). Visible dans Deadline Monitor. Le suffixe du groupe d&rsquo;AOV est ajout&eacute; automatiquement.</li>
<li><b>Comment</b>&nbsp;: Commentaire optionnel visible dans Deadline Monitor.</li>
<li><b>Department</b>&nbsp;: D&eacute;partement associ&eacute; au job (valeur par d&eacute;faut&nbsp;: <i>Denoise</i>).</li>
<li><b>Pool / Secondary Pool</b>&nbsp;: Pools de workers Deadline &agrave; utiliser pour l&rsquo;ex&eacute;cution.</li>
<li><b>Priority</b>&nbsp;: Priorit&eacute; du job, de <code>0</code>&nbsp;(faible) &agrave; <code>100</code>&nbsp;(haute). Valeur par d&eacute;faut&nbsp;: <code>50</code>.</li>
<li><b>Task Timeout</b>&nbsp;: Dur&eacute;e maximale en minutes avant abandon de la t&acirc;che (<code>0</code>&nbsp;= illimit&eacute;).</li>
<li><b>Concurrent Tasks</b>&nbsp;: Nombre de t&acirc;ches pouvant s&rsquo;ex&eacute;cuter simultan&eacute;ment sur un m&ecirc;me worker.</li>
</ul>

<!-- ─── 5. LANCEMENT ─── -->
<h3>5 &mdash; Lancement</h3>
<p>
Cliquez sur <b>Denoise</b>. L&rsquo;outil&nbsp;:
</p>
<ul>
<li>Valide tous les param&egrave;tres (fichier, AOVs, nom de job&hellip;)</li>
<li>G&eacute;n&egrave;re le fichier JSON de configuration dans le dossier de sortie</li>
<li>Soumet les jobs &agrave; Deadline via <code>deadlinecommand.exe</code></li>
<li>Affiche un message de confirmation avec le nombre de jobs soumis</li>
</ul>

<!-- ═══════════════════════════ FICHIERS G&Eacute;N&Eacute;R&Eacute;S ════════════════════════ -->
<h2>Fichiers g&eacute;n&eacute;r&eacute;s</h2>
<ul>
<li>
  <code>&lt;nom&gt;_SETTINGS.json</code>&nbsp;&mdash;
  Configuration transmise &agrave; <code>denoise_batch.exe</code>
  (param&egrave;tres RenderMan, AOVs, plage de frames, asymm&eacute;trie).
</li>
<li>
  <code>&lt;nom&gt;_denoised.####.exr</code>&nbsp;&mdash;
  Fichiers EXR d&eacute;bruit&eacute;s produits dans le dossier de sortie.
</li>
</ul>

</body>
</html>
)HTML";

    ui->textEdit->setHtml(helpHtml);
}

DlgHelp::~DlgHelp()
{
    delete ui;
}
