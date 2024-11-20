from dataclasses import dataclass, field
import subprocess
import pathlib
import tempfile
import shutil
import os


utils_dir = pathlib.Path('.')


@dataclass(frozen=True)
class ExitStatus:
    name: str
    code: int

    def from_int(code):
        if code not in known_statuses:
            known_statuses[code] = ExitStatus(f'EXIT_{code}', code)

        return known_statuses[code]

    def __repr__(self):
        return self.name


EXIT_SUCCESS = ExitStatus('EXIT_SUCCESS', 0)
EXIT_FAILURE = ExitStatus('EXIT_FAILURE', 1)
known_statuses = {
    status.code: status
    for status in [EXIT_SUCCESS, EXIT_FAILURE]
}


@dataclass(frozen=True)
class Result:
    exit_status: ExitStatus
    stdout_written: bool
    stderr_written: bool
    modified_files: set = field(default_factory=set)
    file_contents: dict = field(default_factory=dict)

    def from_process(proc, modified_files, file_contents):
        if proc.returncode in known_statuses:
            returned_status = ExitStatus.from_int(proc.returncode)
        else:
            returned_status = known_statuses[proc.returncode]

        return Result(
            exit_status=returned_status,
            stdout_written=bool(proc.stdout),
            stderr_written=bool(proc.stderr),
            modified_files=modified_files,
            file_contents=file_contents,
            )

    def print(self, qualifier='Expected', verbose=False):
        print(f'{qualifier} result: {self.exit_status.name}', end='')
        if self.stdout_written:
            print(', stdout', end='')
        if self.stderr_written:
            print(', stderr', end='')
        if self.modified_files:
            print(f', files {" ".join(repr(file) for file in self.modified_files)}', end='')
        print()

        if verbose:
            for filename, contents in self.file_contents.items():
                print(f'{filename!r}')
                for line in contents.split('\n'):
                    print(line)


NO_ERRORS = Result(EXIT_SUCCESS, True, False)
START_ERROR = Result(EXIT_FAILURE, False, True)
RUNTIME_ERROR = Result(EXIT_FAILURE, True, True)
def FILE_WRITTEN(file, contents=None):
    if contents is None:
        return Result(EXIT_SUCCESS, True, False, {file})
    return Result(EXIT_SUCCESS, True, False, {file}, {file: contents})


import time
@dataclass
class Test:
    executable: str
    args: list = field(default_factory=list)
    stdin: str = ''
    using_files: set = field(default_factory=set)
    expected_result: Result = NO_ERRORS
    timeout: int = 5
    executable_is_absolute: bool = False

    def __post_init__(self):
        self.actual_result = None
        self.passed = None

    def test(self):
        with tempfile.TemporaryDirectory() as tempdir:
            before = time.time() - 1

            for filename in self.using_files:
                os.makedirs(pathlib.Path(tempdir).joinpath(filename).parent, exist_ok=True)
                shutil.copy(utils_dir.joinpath(filename), pathlib.Path(tempdir).joinpath(filename))
                os.utime(pathlib.Path(tempdir).joinpath(filename), (before, before))

            if self.executable_is_absolute:
                cmd = [self.executable] + self.args
            else:
                cmd = [pathlib.Path(self.executable).absolute().as_posix()] + self.args

            try:
                proc = subprocess.run(
                    cmd, timeout=self.timeout, input=self.stdin,
                    capture_output=True, encoding='utf-8', cwd=tempdir
                )
            except subprocess.TimeoutExpired:
                self.passed = False
                return self.passed

            modified_files = set()
            file_contents = dict()
            for filename in pathlib.Path(tempdir).rglob('**/*'):
                if not filename.is_file(): continue

                mtime = filename.stat().st_mtime
                if mtime > before:
                    modified_files.add(filename.relative_to(tempdir).as_posix())

                if filename.relative_to(tempdir).as_posix() in self.expected_result.file_contents:
                    with open(filename.as_posix(), 'r') as file:
                        contents = ''.join(char for char in file.read() if char in 'XO_\n').strip('\n')
                    file_contents[filename.relative_to(tempdir).as_posix()] = contents

        self.actual_result = Result.from_process(proc, modified_files, file_contents)

        if self.actual_result != self.expected_result:
            self.passed = False
            return self.passed

        self.passed = True
        return self.passed

    def print(self):
        verbose = self.actual_result is not None and self.actual_result.file_contents != self.expected_result.file_contents

        command = ' '.join([self.executable] + self.args)
        if self.stdin:
            print(f'* Check {command!r} with stdin={self.stdin!r}')
        else:
            print(f'* Check {command!r}')

        self.expected_result.print(verbose=verbose)

        if self.passed:
            print('Test: *Passed*')
        else:
            print('Test: *****Failed!*****')
            if self.actual_result is None:
                print('Actual result: timeout')
            else:
                self.actual_result.print(qualifier='Actual', verbose=verbose)


