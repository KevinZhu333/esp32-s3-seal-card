// SPDX-License-Identifier: Apache-2.0
import http from 'node:http';
import { pathToFileURL } from 'node:url';
import { WebSocket, WebSocketServer } from 'ws';

export const OFFER =
  '{"type":"offer","offer_id":"demo-1","open_loops":3}';
export const ACCEPTED =
  '{"type":"decision","offer_id":"demo-1","outcome":"accepted"}';
export const DECLINED =
  '{"type":"decision","offer_id":"demo-1","outcome":"declined"}';
export const PATH = '/seal';

function rejectUpgrade(socket, status) {
  socket.end(
    `HTTP/1.1 ${status}\r\nConnection: close\r\nContent-Length: 0\r\n\r\n`,
  );
}

export function createEndpoint({
  token = process.env.SEAL_BEARER_TOKEN,
  logger = console.log,
} = {}) {
  if (typeof token !== 'string' || token.length === 0) {
    throw new Error('bearer token required');
  }

  const results = [];
  const server = http.createServer((_request, response) => {
    response.writeHead(404, { 'Content-Length': '0' });
    response.end();
  });
  const websocketServer = new WebSocketServer({
    noServer: true,
    perMessageDeflate: false,
    maxPayload: 256,
  });
  let connectionUsed = false;

  server.on('upgrade', (request, socket, head) => {
    if (request.url !== PATH) {
      rejectUpgrade(socket, '404 Not Found');
      return;
    }
    if (request.headers.authorization !== `Bearer ${token}`) {
      rejectUpgrade(socket, '401 Unauthorized');
      return;
    }
    if (connectionUsed) {
      rejectUpgrade(socket, '409 Conflict');
      return;
    }
    connectionUsed = true;
    websocketServer.handleUpgrade(request, socket, head, (websocket) => {
      websocketServer.emit('connection', websocket);
    });
  });

  websocketServer.on('connection', (websocket) => {
    let outcome = null;
    let rejected = false;
    let closeScheduled = false;

    websocket.send(OFFER, { binary: false, compress: false });
    websocket.on('error', () => {
      rejected = true;
      outcome = null;
    });
    websocket.on('message', (data, isBinary) => {
      if (isBinary || data.length > 256 || outcome !== null ||
          (data.toString() !== ACCEPTED && data.toString() !== DECLINED)) {
        rejected = true;
        outcome = null;
      } else {
        outcome = data.toString() === ACCEPTED ? 'accepted' : 'declined';
      }

      if (!closeScheduled) {
        closeScheduled = true;
        setImmediate(() => {
          if (websocket.readyState === WebSocket.OPEN) {
            if (!rejected && outcome !== null) {
              results.push(Object.freeze({ offerId: 'demo-1', outcome }));
              logger(`demo-1 ${outcome}`);
            }
            websocket.close(rejected ? 1008 : 1000);
          }
        });
      }
    });
  });

  return {
    results,
    async listen({ host = '127.0.0.1', port = 0 } = {}) {
      await new Promise((resolve, reject) => {
        server.once('error', reject);
        server.listen(port, host, resolve);
      });
      const address = server.address();
      return `ws://${host}:${address.port}${PATH}`;
    },
    async close() {
      for (const websocket of websocketServer.clients) {
        websocket.terminate();
      }
      await new Promise((resolve) => websocketServer.close(resolve));
      await new Promise((resolve) => server.close(resolve));
    },
  };
}

if (process.argv[1] &&
    import.meta.url === pathToFileURL(process.argv[1]).href) {
  const endpoint = createEndpoint();
  await endpoint.listen({ port: 8080 });
}
