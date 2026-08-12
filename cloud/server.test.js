// SPDX-License-Identifier: Apache-2.0
import assert from 'node:assert/strict';
import { randomUUID } from 'node:crypto';
import { once } from 'node:events';
import test from 'node:test';
import WebSocket from 'ws';

import { ACCEPTED, createEndpoint, DECLINED, OFFER } from './server.js';

async function startEndpoint() {
  const token = `test-${randomUUID()}`;
  const endpoint = createEndpoint({ token, logger: () => {} });
  const url = await endpoint.listen();
  return { endpoint, token, url };
}

async function openClient(url, token) {
  const websocket = new WebSocket(url, {
    headers: { Authorization: `Bearer ${token}` },
    perMessageDeflate: false,
    maxPayload: 256,
  });
  const offer = once(websocket, 'message');
  await once(websocket, 'open');
  return { websocket, offer };
}

async function expectRejected(url, status, headers) {
  const websocket = new WebSocket(url, { headers });
  const [, response] = await once(websocket, 'unexpected-response');
  assert.equal(response.statusCode, status);
  response.resume();
}

async function receiveOffer(client) {
  const [data, isBinary] = await client.offer;
  assert.equal(isBinary, false);
  assert.equal(data.toString(), OFFER);
}

test('requires a runtime bearer token', () => {
  assert.throws(() => createEndpoint({ token: '' }), /bearer token required/);
});

test('rejects missing and wrong authorization', async (context) => {
  const { endpoint, token, url } = await startEndpoint();
  context.after(() => endpoint.close());
  await expectRejected(url, 401, undefined);
  await expectRejected(url,
                       401,
                       { Authorization: `Bearer wrong-${token.length}` });
  await expectRejected(url.replace('/seal', '/other'),
                       404,
                       { Authorization: `Bearer ${token}` });
  assert.deepEqual(endpoint.results, []);
});

for (const [name, message, outcome] of [
  ['accepted', ACCEPTED, 'accepted'],
  ['declined', DECLINED, 'declined'],
]) {
  test(`sends one exact offer and records one ${name} result`,
    async (context) => {
      const { endpoint, token, url } = await startEndpoint();
      context.after(() => endpoint.close());
      const client = await openClient(url, token);
      const { websocket } = client;
      await receiveOffer(client);
      websocket.send(message);
      const [code] = await once(websocket, 'close');
      assert.equal(code, 1000);
      assert.deepEqual(endpoint.results, [{ offerId: 'demo-1', outcome }]);
      await expectRejected(url,
                           409,
                           { Authorization: `Bearer ${token}` });
    });
}

test('rejects invalid and duplicate messages without a result',
  async (context) => {
    const invalid = await startEndpoint();
    context.after(() => invalid.endpoint.close());
    let client = await openClient(invalid.url, invalid.token);
    let { websocket } = client;
    await receiveOffer(client);
    websocket.send('{}');
    await once(websocket, 'close');
    assert.deepEqual(invalid.endpoint.results, []);

    const duplicate = await startEndpoint();
    context.after(() => duplicate.endpoint.close());
    client = await openClient(duplicate.url, duplicate.token);
    ({ websocket } = client);
    await receiveOffer(client);
    websocket.send(ACCEPTED);
    websocket.send(ACCEPTED);
    await once(websocket, 'close');
    assert.deepEqual(duplicate.endpoint.results, []);

    const oversized = await startEndpoint();
    context.after(() => oversized.endpoint.close());
    client = await openClient(oversized.url, oversized.token);
    ({ websocket } = client);
    await receiveOffer(client);
    websocket.send('x'.repeat(257));
    await once(websocket, 'close');
    assert.deepEqual(oversized.endpoint.results, []);
  });

test('result history does not persist across endpoint instances',
  async () => {
    const first = await startEndpoint();
    const client = await openClient(first.url, first.token);
    const { websocket } = client;
    await receiveOffer(client);
    websocket.send(DECLINED);
    await once(websocket, 'close');
    assert.equal(first.endpoint.results.length, 1);
    await first.endpoint.close();

    const second = await startEndpoint();
    assert.deepEqual(second.endpoint.results, []);
    await second.endpoint.close();
  });
