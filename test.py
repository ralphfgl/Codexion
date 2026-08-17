import subprocess
import os

# --- CONFIGURATION ---
EXECUTABLE = "./codexion"  # Change this if your binary has a different name

# List of tests: (Command arguments, Short description for you)
TESTS = [
    # --- Question 4 (Easy) ---
    (
        "5 800 200 200 100 7 0 edf",
        "Q4: NO burnout. Simulation must stop when ALL 5 coders have compiled at least 7 times.",
    ),
    (
        "4 800 200 200 100 5 0 edf",
        "Q4: NO burnout. Simulation must stop when ALL 4 coders have compiled at least 5 times.",
    ),
    (
        "5 900 200 200 100 5 0 fifo",
        "Q4: NO burnout. Verify it accepts 'fifo' and runs to completion (check logging).",
    ),
    # --- Question 5 (Less Easy) ---
    (
        "1 800 200 200 100 1 0 edf",
        "Q5: MUST BURN OUT immediately. 1 coder, 1 dongle -> impossible to compile.",
    ),
    (
        "2 310 200 200 100 3 0 edf",
        "Q5: AT LEAST ONE MUST BURN OUT. Check if logs are < 10ms after actual burnout.",
    ),
    (
        "4 310 200 100 80 5 0 edf",
        "Q5: AT LEAST ONE MUST BURN OUT. Verify state transitions + no dongle duplication.",
    ),
    # --- Question 6 (Medium) ---
    (
        "5 1500 200 200 100 5 100 edf",
        "Q6: NO burnout. Verify released dongles cannot be re-granted before 100ms cooldown.",
    ),
    (
        "5 900 200 200 100 5 0 edf",
        "Q6: Check EDF scheduler. Verify grant order follows earliest burnout deadline.",
    ),
    (
        "5 900 200 200 100 5 0 fifo",
        "Q6: Check FIFO scheduler. Verify grant order follows arrival order.",
    ),
    (
        "3 1000 200 200 300 3 0 edf",
        "Q6: Verify each coder spends EXACTLY 300ms in refactoring before trying to get dongles.",
    ),
    # --- Question 7 (Recode - Tie-breaker) ---
    (
        "3 2000 300 0 100 2 0 edf",
        "Q7: EDF TIE-BREAKER. If deadlines are equal, the HIGHER coder_id MUST get the dongle first.",
    ),
]


def main():
    if not os.path.exists(EXECUTABLE):
        print(f"❌ ERROR: Could not find executable '{EXECUTABLE}'.")
        return

    print("=" * 60)
    print(" MANUAL EVALUATION SCRIPT")
    print(" Press ENTER after each test to run the next one.")
    print("=" * 60)

    for args, desc in TESTS:
        cmd = f"{EXECUTABLE} {args}"

        print("\n" + "-" * 60)
        print(f"📝 DESCRIPTION: {desc}")
        print(f"💻 NEXT COMMAND: {cmd}")
        input("▶ Press ENTER to run this command...")

        # Run the command
        print("Running... (output below)")
        subprocess.run(cmd, shell=True)

    print("\n✅ All tests completed.")


if __name__ == "__main__":
    main()
