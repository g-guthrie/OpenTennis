// What carries messages between two who play together. A wire has
//   send(message)          arrives for certain, and in order
//   hurry(keys, is_quiet)  an Int32Array, as fast as can be; it may get lost. is_quiet: nothing has been heard for a while
//   close(), is_direct()
// and calls hear() with whatever the other one sent, one way or the other.
const Wires = (() => {
  const any_name = () => Array.from(crypto.getRandomValues(new Uint8Array(8)), b => b.toString(16).padStart(2, "0")).join("");

  function between_windows(name, hear) { // of one browser
    const channel = new BroadcastChannel("tennis-" + name);
    channel.onmessage = e => hear(e.data);
    const send = message => channel.postMessage(message);
    return { send, hurry: send, close: () => channel.close(), is_direct: () => true };
  }

  // Through the page's own server, that hands on what it is sent (server.mjs, worker.js). The two also try to reach each other without it:
  // that is the quicker way, and one lost message does not hold up the next. Whichever way is open is taken.
  function online(name, hear, tells_state) {
    const url = new URL("room/" + name, location.href);
    url.protocol = url.protocol.replace("http", "ws");
    url.search = "?id=" + any_name(); // the same for as long as this page is open
    let socket = null, peer = null, direct = null, is_closed = false, tries = 0, seat = 0, waiting = [];

    function connect() {
      const s = socket = new WebSocket(url);
      s.binaryType = "arraybuffer";
      s.onopen = () => { tries = 0; for (const message of waiting.splice(0)) s.send(message); };
      s.onmessage = ({ data }) => {
        if (data instanceof ArrayBuffer) return hear(new Int32Array(data));
        const message = JSON.parse(data);
        if (message.is === "seat") seat = message.seat;
        if (message.is === "reach") return reached(message).catch(() => {});
        if (message.is === "there" && !seat) reach().catch(() => {}); // both are: the first one calls
        if (message.is === "full") is_closed = true;
        hear(message);
      };
      s.onclose = () => { // the match goes on over the direct way, or waits
        if (is_closed) return;
        if (++tries > 1) tells_state(tries > 5);
        if (!is_closed) setTimeout(connect, Math.min(2000, 150 * tries));
      };
    }

    function send(message) {
      const text = JSON.stringify(message);
      if (socket.readyState === WebSocket.OPEN) socket.send(text);
      else waiting.push(text);
    }

    // ---- without the server ----

    function make_peer() {
      peer?.close();
      direct = null;
      peer = new RTCPeerConnection({ iceServers: [{ urls: "stun:stun.cloudflare.com:3478" }] });
      peer.onicecandidate = ({ candidate }) => { if (candidate) send({ is: "reach", candidate }); };
      peer.ondatachannel = ({ channel }) => use(channel);
    }
    function use(channel) {
      channel.binaryType = "arraybuffer";
      channel.onopen = () => { direct = channel; };
      channel.onclose = () => { if (direct === channel) direct = null; };
      channel.onmessage = ({ data }) => hear(new Int32Array(data));
    }
    async function reach() {
      if (!window.RTCPeerConnection || direct?.readyState === "open") return;
      make_peer();
      use(peer.createDataChannel("keys", { ordered: false, maxRetransmits: 0 }));
      await peer.setLocalDescription();
      send({ is: "reach", description: peer.localDescription });
    }
    async function reached({ description, candidate }) {
      if (description?.type === "offer") {
        make_peer();
        await peer.setRemoteDescription(description);
        await peer.setLocalDescription();
        send({ is: "reach", description: peer.localDescription });
      } else if (description) await peer.setRemoteDescription(description);
      else if (peer) await peer.addIceCandidate(candidate);
    }

    connect();
    return {
      send,
      hurry(keys, is_quiet) {
        if (direct?.readyState === "open") direct.send(keys);
        if ((!direct || is_quiet) && socket.readyState === WebSocket.OPEN && socket.bufferedAmount < 2000) socket.send(keys);
      },
      close() { is_closed = true; peer?.close(); setTimeout(() => socket.close(), 200); }, // the last word has to get out
      is_direct: () => !!direct,
    };
  }

  return { between_windows, online, any_name };
})();
