"""Run after `pio run -e display-sim`. Requires Node 22.4+ for WebSocket tests."""

import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time
from uuid import UUID


PROGRAM = Path(__file__).resolve().parents[1] / '.pio/build/display-sim/program'


def read_identity():
    # The second client must receive only its own reply, not a broadcast of the first client's ID response.
    script = """
        import assert from 'node:assert/strict';
        import {once} from 'node:events';
        const first = new WebSocket('ws://127.0.0.1:8080/ws');
        const second = new WebSocket('ws://127.0.0.1:8080/ws');
        setTimeout(() => { throw Error('Missing WebSocket response'); }, 5000);
        await Promise.all([once(first, 'open'), once(second, 'open')]);

        function request(socket, command, responseType) {
            return new Promise(resolve => {
                function receive({data}) {
                    const message = JSON.parse(data);
                    if (message.tp !== responseType) return;
                    socket.removeEventListener('message', receive);
                    resolve(message);
                }
                socket.addEventListener('message', receive);
                socket.send(JSON.stringify(command));
            });
        }

        const replies = [];
        second.onmessage = ({data}) => {
            const message = JSON.parse(data);
            if (message.tp === 'res:identity') replies.push(message);
        };
        const {rid, ...identity} = await request(first, {tp: 'req:identity', rid: 'probe'}, 'res:identity');
        assert.equal(rid, 'probe');
        const repeated = await request(second, {tp: 'req:identity'}, 'res:identity');
        assert.deepEqual(repeated, identity);
        assert.deepEqual(replies, [identity]);
        const ota = await request(second, {tp: 'req:ota-settings'}, 'res:ota-settings');
        assert.ok(!Object.hasOwn(ota, 'deviceId'));
        process.stdout.write(JSON.stringify(identity), () => process.exit(0));
    """
    return json.loads(subprocess.check_output(['node', '--input-type=module', '-e', script], timeout=8))


def boot(root, *, unavailable=False, ap=False):
    with socket.socket() as check:
        check.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        check.bind(('127.0.0.1', 8080))
    command = [PROGRAM, '--ap'] if ap else [PROGRAM]
    with subprocess.Popen(command, cwd=root, env=dict(os.environ, SDL_VIDEODRIVER='dummy'),
                          stdout=subprocess.DEVNULL) as sim:
        try:
            deadline = time.monotonic() + 15
            while time.monotonic() < deadline:
                if sim.poll() is not None:
                    raise RuntimeError(f'Simulator exited with {sim.returncode}')
                try:
                    with socket.create_connection(('127.0.0.1', 8080), timeout=2):
                        pass
                except OSError:
                    time.sleep(0.1)
                    continue
                data = read_identity()
                if unavailable:
                    assert data == {'tp': 'res:identity', 'error': 'device_identity_unavailable'}
                    return
                device = UUID(data['deviceId'])
                assert device.version == 4 and str(device) == data['deviceId']
                assert data == {'tp': 'res:identity', 'deviceId': str(device)}
                return str(device)
            raise TimeoutError('Simulator server did not start')
        finally:
            if sim.poll() is None:
                sim.terminate()
                try:
                    sim.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    sim.kill()


def test_migration():
    with tempfile.TemporaryDirectory() as tmp:
        nvs = Path(tmp) / 'sim_data/nvs'
        nvs.mkdir(parents=True)
        settings = nvs / 'controller.json'
        identity = nvs / 'identity.json'
        legacy = {'ws': 'test-network', 'wp': 'sim-only', 'mn': 'coffee', 'ts': '141', 'to': '3'}
        settings.write_text(json.dumps(legacy))
        original = boot(tmp)
        assert json.loads(identity.read_text()) == {'deviceId': original}
        assert json.loads(settings.read_text()).items() >= legacy.items()
        written = identity.stat().st_mtime_ns
        assert boot(tmp) == original
        # A hostname change must not rewrite the identity file.
        legacy['mn'] = 'renamed-coffee'
        settings.write_text(json.dumps(legacy))
        assert boot(tmp) == original
        assert identity.stat().st_mtime_ns == written
        assert json.loads(settings.read_text()).items() >= legacy.items()
        identity.write_text(json.dumps({'deviceId': 'broken'}))
        boot(tmp, unavailable=True)
        assert json.loads(identity.read_text()) == {'deviceId': 'broken'}
        identity.unlink()
        assert boot(tmp) != original
        print('Migration, restart, legacy settings change, corruption and identity reset passed')


def test_storage_failures():
    with tempfile.TemporaryDirectory() as tmp:
        nvs = Path(tmp) / 'sim_data/nvs'
        nvs.mkdir(parents=True)
        identity = nvs / 'identity.json'
        invalid_records = (
            '{"deviceId":"truncated', 'null', '[]', '{"deviceId":""}', '{}trailing',
            json.dumps({'deviceId': '550e8400-e29b-11d4-a716-446655440000'}),
            json.dumps({'deviceId': '550e8400-e29b-41d4-a716-446655440000\x00bad'}),
            json.dumps({'other': 'valid', 'deviceId': None}),
        )
        for invalid in invalid_records:
            identity.write_text(invalid)
            boot(tmp, unavailable=True)
            assert identity.read_text() == invalid
        identity.write_text('{}\n')
        assert boot(tmp) == boot(tmp)
        identity.unlink()
        identity.symlink_to(nvs / 'missing' / 'file')
        boot(tmp, unavailable=True)
        assert identity.is_symlink()
        identity.unlink()
        # A partial file left by an interrupted write is not a committed identity.
        stale = nvs / 'identity.json.tmp'
        stale.write_text('partial')
        original = boot(tmp, ap=True)
        assert boot(tmp) == original
        assert stale.read_text() == 'partial'
        print('Storage errors, stale temporary file and AP to station transition passed')

    with tempfile.TemporaryDirectory() as tmp:
        # A dangling directory link prevents file creation even with elevated privileges.
        nvs = Path(tmp) / 'sim_data/nvs'
        nvs.parent.mkdir()
        nvs.symlink_to(Path(tmp) / 'missing', target_is_directory=True)
        boot(tmp, unavailable=True)
        assert not (nvs / 'identity.json').exists()
        nvs.unlink()
        recovered = boot(tmp)
        assert boot(tmp) == recovered
        print('Write failure, recovery and WebSocket identity checks passed')


if __name__ == '__main__':
    if not __debug__:
        raise SystemExit('Run without -O: identity checks require assertions')
    test_migration()
    test_storage_failures()
