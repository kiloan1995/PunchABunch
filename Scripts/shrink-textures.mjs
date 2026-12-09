// Shrinks large texture sources in the project (8K -> 1K, 4K -> 512) by running
// Scripts/Content/shrink_fab_textures.py through the Unreal pythonscript commandlet.
//
//   npm run shrink-textures                 resize everything under /Game/Fab
//   npm run shrink-textures:dry             only list what would change
//   npm run shrink-textures -- /Game/Other  use a different content folder
//
// The editor must be closed. Set UE_ROOT to use another engine install.
import { execFileSync, spawnSync } from "node:child_process";
import { copyFileSync, existsSync, readFileSync, mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const projectDir = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const uproject = join(projectDir, "PunchABunch.uproject");
const ueRoot = process.env.UE_ROOT ?? "C:\\Program Files\\Epic Games\\UE_5.9";
const editorCmd = join(ueRoot, "Engine", "Binaries", "Win64", "UnrealEditor-Cmd.exe");
const script = join(projectDir, "Scripts", "Content", "shrink_fab_textures.py");
const report = join(projectDir, "Saved", "Logs", "shrink_textures.log");

const args = process.argv.slice(2);
const dryRun = args.includes("--dry-run");
const root = args.find((a) => a.startsWith("/Game")) ?? "/Game/Fab";

if (!existsSync(editorCmd)) {
  console.error(`Unreal not found at ${editorCmd}. Set UE_ROOT to your engine folder.`);
  process.exit(1);
}

const tasks = execFileSync("tasklist", ["/FI", "IMAGENAME eq UnrealEditor.exe", "/NH"], { encoding: "utf8" });
if (/UnrealEditor\.exe/i.test(tasks)) {
  console.error("Unreal Editor is running. Close it first, then run this again.");
  process.exit(1);
}

// The commandlet mis-parses a -script path that contains a space, and the
// project lives under "repos games", so run a copy from a temp folder.
const tmp = mkdtempSync(join(tmpdir(), "pab-shrink-"));
const scriptCopy = join(tmp, "shrink_fab_textures.py");
copyFileSync(script, scriptCopy);

console.log(`${dryRun ? "Dry run" : "Resizing"} textures under ${root} (this can take a few minutes)...`);
const result = spawnSync(
  editorCmd,
  [uproject, "-run=pythonscript", `-script=${scriptCopy}`, "-unattended", "-nosplash"],
  {
    env: { ...process.env, PAB_SHRINK_ROOT: root, PAB_SHRINK_DRY_RUN: dryRun ? "1" : "0" },
    stdio: ["ignore", "ignore", "inherit"],
  },
);
rmSync(tmp, { recursive: true, force: true });

if (existsSync(report)) {
  const lines = readFileSync(report, "utf8").trim().split(/\r?\n/);
  const counts = {};
  for (const l of lines) {
    const m = l.match(/: (\d+) -> (\d+)$/);
    if (m) counts[`${m[1]} -> ${m[2]}`] = (counts[`${m[1]} -> ${m[2]}`] ?? 0) + 1;
  }
  for (const [k, n] of Object.entries(counts)) console.log(`  ${String(n).padStart(4)} x ${k}`);
  for (const l of lines.filter((l) => l.startsWith("FAILED"))) console.log(`  ${l}`);
  console.log(lines.at(-1));
  console.log(`Full report: ${report}`);
}
process.exit(result.status ?? 1);
