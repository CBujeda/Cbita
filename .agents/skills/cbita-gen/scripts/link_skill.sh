#!/usr/bin/env bash
# Symlink Cbita agent skills into multiple AI coding agent skill directories.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
SKILLS_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd -P)"

SKILL_ARG="cbita-gen"
SCOPE="global"
TARGET_CSV="all"
PROJECT_DIR="$PWD"
DRY_RUN=0

usage() {
    cat << 'EOF'
Usage: link_skill.sh [options]

Symlink one or all skills from .agents/skills/ into AI agent skill directories
without duplicating files.

Options:
  --skill <name|all>      Skill name to link, or "all" (default: cbita-gen)
  --scope <global|project> Target scope (default: global)
  --target <csv>          Comma-separated targets: agents,antigravity,claude,cursor,codex,all
                          (default: all)
  --project-dir <path>    Project root when --scope project is used (default: $PWD)
  --dry-run               Print planned actions without making changes
  -h, --help              Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --skill)
            [[ $# -ge 2 ]] || { echo "Error: --skill requires a value." >&2; exit 1; }
            SKILL_ARG="$2"
            shift 2
            ;;
        --scope)
            [[ $# -ge 2 ]] || { echo "Error: --scope requires a value." >&2; exit 1; }
            SCOPE="$2"
            shift 2
            ;;
        --target)
            [[ $# -ge 2 ]] || { echo "Error: --target requires a value." >&2; exit 1; }
            TARGET_CSV="$2"
            shift 2
            ;;
        --project-dir)
            [[ $# -ge 2 ]] || { echo "Error: --project-dir requires a value." >&2; exit 1; }
            PROJECT_DIR="$2"
            shift 2
            ;;
        --dry-run)
            DRY_RUN=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Error: Unknown option '$1'." >&2
            usage >&2
            exit 1
            ;;
    esac
done

if [[ "$SCOPE" != "global" && "$SCOPE" != "project" ]]; then
    echo "Error: --scope must be 'global' or 'project', got '$SCOPE'." >&2
    exit 1
fi

if [[ "$SCOPE" == "project" ]]; then
    if [[ ! -d "$PROJECT_DIR" ]]; then
        echo "Error: --project-dir '$PROJECT_DIR' does not exist." >&2
        exit 1
    fi
    PROJECT_DIR="$(cd "$PROJECT_DIR" && pwd -P)"
fi

# Resolve skills to link
declare -a SKILLS=()
if [[ "$SKILL_ARG" == "all" ]]; then
    for dir in "$SKILLS_ROOT"/*; do
        if [[ -d "$dir" && -f "$dir/SKILL.md" ]]; then
            SKILLS+=("$(basename "$dir")")
        fi
    done
    if [[ "${#SKILLS[@]}" -eq 0 ]]; then
        echo "Error: No skills containing SKILL.md found under $SKILLS_ROOT." >&2
        exit 1
    fi
else
    if [[ ! -d "$SKILLS_ROOT/$SKILL_ARG" || ! -f "$SKILLS_ROOT/$SKILL_ARG/SKILL.md" ]]; then
        echo "Error: Skill '$SKILL_ARG' not found at $SKILLS_ROOT/$SKILL_ARG." >&2
        exit 1
    fi
    SKILLS+=("$SKILL_ARG")
fi

# Expand targets
declare -a RAW_TARGETS=()
if [[ "$TARGET_CSV" == "all" ]]; then
    RAW_TARGETS=(agents antigravity claude cursor codex)
else
    IFS=',' read -r -a RAW_TARGETS <<< "$TARGET_CSV"
fi

resolve_target_dir() {
    local target="$1"
    if [[ "$SCOPE" == "global" ]]; then
        case "$target" in
            agents)      printf '%s\n' "$HOME/.agents/skills" ;;
            antigravity) printf '%s\n' "$HOME/.gemini/config/skills" ;;
            claude)      printf '%s\n' "$HOME/.claude/skills" ;;
            cursor)      printf '%s\n' "$HOME/.cursor/skills" ;;
            codex)       printf '%s\n' "$HOME/.codex/skills" ;;
            *) return 1 ;;
        esac
    else
        case "$target" in
            agents)      printf '%s\n' "$PROJECT_DIR/.agents/skills" ;;
            antigravity) printf '%s\n' "$PROJECT_DIR/.agents/skills" ;;
            claude)      printf '%s\n' "$PROJECT_DIR/.claude/skills" ;;
            cursor)      printf '%s\n' "$PROJECT_DIR/.cursor/skills" ;;
            codex)       printf '%s\n' "$PROJECT_DIR/.agents/skills" ;;
            *) return 1 ;;
        esac
    fi
}

# Deduplicate resolved target directories while preserving order
declare -A SEEN_DIRS=()
declare -a TARGET_DIRS=()
for raw in "${RAW_TARGETS[@]}"; do
    t="$(printf '%s' "$raw" | tr -d '[:space:]')"
    [[ -n "$t" ]] || continue
    if [[ "$t" == "all" ]]; then
        for sub in agents antigravity claude cursor codex; do
            dir="$(resolve_target_dir "$sub")"
            if [[ -z "${SEEN_DIRS[$dir]+x}" ]]; then
                SEEN_DIRS["$dir"]=1
                TARGET_DIRS+=("$dir")
            fi
        done
        continue
    fi
    if ! dir="$(resolve_target_dir "$t")"; then
        echo "Error: Unknown target '$t'. Expected: agents,antigravity,claude,cursor,codex,all" >&2
        exit 1
    fi
    if [[ -z "${SEEN_DIRS[$dir]+x}" ]]; then
        SEEN_DIRS["$dir"]=1
        TARGET_DIRS+=("$dir")
    fi
done

for skill in "${SKILLS[@]}"; do
    src="$SKILLS_ROOT/$skill"
    src_real="$(readlink -f "$src")"
    for target_dir in "${TARGET_DIRS[@]}"; do
        dest="$target_dir/$skill"
        dest_parent_real="$(readlink -f "$target_dir" 2>/dev/null || printf '%s' "$target_dir")"
        if [[ "$dest_parent_real/$skill" == "$src_real" ]]; then
            echo "[SKIP] $dest (same path as source)"
            continue
        fi

        if [[ -L "$dest" ]]; then
            current="$(readlink -f "$dest" 2>/dev/null || readlink "$dest")"
            if [[ "$current" == "$src_real" ]]; then
                echo "[OK]   $dest -> $src_real (already linked)"
                continue
            fi
            if [[ "$DRY_RUN" -eq 1 ]]; then
                echo "[DRY]  ln -sfn \"$src_real\" \"$dest\" (update existing symlink)"
            else
                ln -sfn "$src_real" "$dest"
                echo "[LINK] $dest -> $src_real (updated)"
            fi
        elif [[ -e "$dest" ]]; then
            echo "[WARN] Skipping $dest (exists and is not a symlink; will not overwrite)" >&2
        else
            if [[ "$DRY_RUN" -eq 1 ]]; then
                echo "[DRY]  mkdir -p \"$target_dir\" && ln -sfn \"$src_real\" \"$dest\""
            else
                mkdir -p "$target_dir"
                ln -sfn "$src_real" "$dest"
                echo "[LINK] $dest -> $src_real"
            fi
        fi
    done
done
