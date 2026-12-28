// Two who want to play each other. The server hands on what one says to the other and understands none of it.
// Who loses his line keeps his seat for a while, unless somebody comes for it. A socket has send() and close().
const KEPT = 30000; // ms

export class Room {
  seats = [null, null]; // { id, socket, leaves: a timer }

  comes(id, socket) {
    let seat = this.seats.findIndex(s => s?.id === id);
    if (seat < 0) seat = this.seats.indexOf(null);
    if (seat < 0) seat = this.is_given_up(this.seats.findIndex(s => !s.socket));
    if (seat < 0) {
      socket.send('{"is":"full"}');
      return socket.close();
    }
    const before = this.seats[seat];
    clearTimeout(before?.leaves);
    this.seats[seat] = { id, socket };
    before?.socket?.close();
    socket.send(JSON.stringify({ is: "seat", seat }));
    if (this.seats.every(s => s?.socket)) this.seats.forEach(s => s.socket.send('{"is":"there"}'));
  }

  hears(socket, message) {
    const seat = this.seats.findIndex(s => s?.socket === socket);
    if (seat < 0) return;
    this.seats[1 - seat]?.socket?.send(message);
    if (message === '{"is":"bye"}') this.seats[seat] = null;
  }

  goes(socket) {
    const seat = this.seats.findIndex(s => s?.socket === socket), who = this.seats[seat];
    if (!who) return;
    who.socket = null;
    who.leaves = setTimeout(() => this.is_given_up(seat), KEPT);
  }

  is_given_up(seat) { // the seat, if there is one
    if (seat < 0) return seat;
    clearTimeout(this.seats[seat].leaves);
    this.seats[seat] = null;
    this.seats[1 - seat]?.socket?.send('{"is":"gone"}');
    return seat;
  }

  is_empty() { return this.seats.every(s => !s); }
}
