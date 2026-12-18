#!/usr/bin/env python3
"""Run the extra Y86-64 simulator tests in this directory.

The cases are deliberately kept outside test/ and answer/ so the original
course fixtures stay untouched.  Every expected snapshot was produced by an
independent simulator that follows the Y86-64 reference semantics (not by
the project implementation under test).
"""
import argparse
import difflib
import json
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bin', required=True, help='simulator command')
    parser.add_argument('--case', action='append', default=[],
                        help='run only this case (may be repeated)')
    parser.add_argument('--save_mid', action='store_true',
                        help='save actual output under extra_tests/temp_answer/')
    args = parser.parse_args()

    command = shlex.split(args.bin)
    if not command:
        parser.error('empty simulator command')

    root = Path(__file__).resolve().parent
    expected_dir = root / 'expected'
    if not expected_dir.is_dir():
        print('extra_tests/expected/ is not present; only the .yo cases are shipped.',
              file=sys.stderr)
        return 1
    answers = sorted(expected_dir.glob('*.json'))
    if args.case:
        wanted = set(args.case)
        answers = [p for p in answers if p.stem in wanted]
    if not answers:
        print('No matching extra test cases found.', file=sys.stderr)
        return 1

    passed = 0
    with tempfile.TemporaryDirectory() as temporary:
        output_dir = root / 'temp_answer' if args.save_mid else Path(temporary)
        output_dir.mkdir(exist_ok=True)
        for answer_path in answers:
            name = answer_path.stem
            input_path = root / f'{name}.yo'
            output_path = output_dir / answer_path.name
            error = actual = expected = None
            try:
                with answer_path.open(encoding='utf-8') as source:
                    expected = json.load(source)
                with output_path.open('w', encoding='utf-8') as output:
                    with input_path.open('rb') as source:
                        result = subprocess.run(command, stdin=source, stdout=output,
                                                stderr=subprocess.PIPE, timeout=2)
                if result.returncode:
                    error = f'exit code {result.returncode}'
                    details = result.stderr.decode('utf-8', errors='replace').strip()
                    if details:
                        error += f': {details[:500]}'
                else:
                    with output_path.open(encoding='utf-8') as source:
                        actual = json.load(source)
            except subprocess.TimeoutExpired:
                error = 'execution timed out after 2 seconds'
            except (OSError, ValueError) as exc:
                error = str(exc)

            if error is None and actual == expected:
                print(f'[PASS] {name}')
                passed += 1
                continue

            print(f'[FAIL] {name}' + (f' ({error})' if error else ''))
            if error is None:
                actual_text = json.dumps(actual, indent=2, sort_keys=True).splitlines()
                expected_text = json.dumps(expected, indent=2, sort_keys=True).splitlines()
                diff = list(difflib.unified_diff(actual_text, expected_text,
                                                 fromfile='actual', tofile='expected',
                                                 lineterm=''))
                print('\n'.join(diff[:80]))
                if len(diff) > 80:
                    print(f'... {len(diff) - 80} more diff lines')

    print('\n' + '=' * 40)
    print(f'Extra Test Cases Passed: {passed} / {len(answers)}')
    print('=' * 40)
    return 0 if passed == len(answers) else 1


if __name__ == '__main__':
    sys.exit(main())
