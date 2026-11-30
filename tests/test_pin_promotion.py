#!/usr/bin/env python3
"""Actual pin helpers against synthetic files, no network. Assisted-by: Briar."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
OLD='c121219d704fc159f37c9da1fc946aba0379454a'
NEW='32a1f89ae0e320396644e4c37c05cca9b21e5364'
CONSUMERS={'zephyr-rt1186-f1':'f1-controller/west.yml',
           'zephyr-rt1170-room-display':'room-display/west.yml',
           'zephyr-rt1186-eink':'mender-mcu-integration/west.yml',
           'zephyr-mcx-f1-flexi':'app/west.yml'}

def manifest(revision):
    return 'manifest:\n  projects:\n    - name: mender-mcu\n      revision: '+revision+'\n'

with tempfile.TemporaryDirectory(prefix='pin-promotion-') as temporary:
    work=Path(temporary);shared=work/'mender-mcu';scripts=shared/'scripts'
    scripts.mkdir(parents=True)
    for name in ('bump-consumer-pins.sh','check-consumer-pin.sh'):
        shutil.copyfile(ROOT/'scripts'/name,scripts/name)
    (shared/'DD_PIN').write_text(OLD+'\n')
    (shared/'PIN-POLICY.md').write_text(
        '| **West `revision`** | **`'+OLD+'`** |\n'
        '| Short | `c121219` |\n'
        '| **Immutable tag** | `dd-pin-c121219` planned |\n'
        'Historical provenance tag dd-pin-c121219 must remain unchanged.\n')
    files=[]
    for repo,relative in CONSUMERS.items():
        path=work/repo/relative;path.parent.mkdir(parents=True)
        path.write_text(manifest(OLD));files.append(path)
    env=dict(os.environ,DD_ROOT=str(work))
    # No inherited override may hide an incorrect default consumer set.
    env.pop('MENDER_MCU_CONSUMERS',None)
    env.pop('MENDER_MCU_DD_PIN_FILE',None)
    def run(script,args,expected=0):
        result=subprocess.run(['bash',str(scripts/script),*map(str,args)],env=env,
                              capture_output=True,text=True,timeout=10)
        assert result.returncode==expected,(script,result.returncode,result.stderr)
        return result.stdout
    dry=run('bump-consumer-pins.sh',[NEW])
    assert all(str(path) in dry for path in files)
    assert (shared/'DD_PIN').read_text().strip()==OLD
    run('bump-consumer-pins.sh',[NEW,'--apply'])
    assert (shared/'DD_PIN').read_text().strip()==NEW
    policy=(shared/'PIN-POLICY.md').read_text()
    assert '| **Immutable tag** | `dd-pin-32a1f89` planned |' in policy
    assert 'Historical provenance tag dd-pin-c121219 must remain unchanged.' in policy
    for path in files:
        assert path.read_text()==manifest(NEW)
        run('check-consumer-pin.sh',[path])
    target=files[0]
    for text,code in ((manifest(NEW[:7]),3),(manifest(OLD),5),('manifest: {}\n',2)):
        target.write_text(text);run('check-consumer-pin.sh',[target],code)
    target.write_text(manifest(NEW));(shared/'DD_PIN').write_text('invalid\n')
    run('check-consumer-pin.sh',[target],4)
    run('bump-consumer-pins.sh',['invalid'],1)
print('PASS actual pin helpers: four default consumers, dry-run preservation, full-SHA promotion, historical-tag preservation, short/mismatch/missing/invalid-pin denials; synthetic local files only, no network/CI equivalence.')
