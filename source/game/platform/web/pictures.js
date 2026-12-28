// Pictures: the browser unpacks them while the game goes on. A pack has only a small one of each, so that a match can begin soon; the full
// ones lie in a file beside it (NAME-full.bin: tools/match/lighter.py) and take their place.
const Pictures = (() => {
  const AT_ONCE = 6;          // so many are unpacked at the same time
  const A_FRAME = 1.2e6;      // points that go to the graphics card between two pictures of the match
  let asked = [];             // what the game has asked for since take(): { texture, is_colour, is_there }

  async function unpack(bytes, { texture, is_colour }, is_smooth) {
    const picture = await createImageBitmap(new Blob([bytes], { type: kind_of(bytes) }), { premultiplyAlpha: "none", colorSpaceConversion: "none" });
    if (is_smooth) await room_for(picture.width * picture.height);
    const gl = GLctx, to = GL.textures[texture];
    if (to) { // not if its court or player has gone meanwhile
      gl.bindTexture(gl.TEXTURE_2D, to);
      gl.texImage2D(gl.TEXTURE_2D, 0, is_colour ? gl.SRGB8_ALPHA8 : gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, picture);
      gl.generateMipmap(gl.TEXTURE_2D);
    }
    picture.close();
  }
  const kind_of = bytes => bytes[0] === 0x89 ? "image/png" : bytes[0] === 0xff ? "image/jpeg" : "image/avif";

  let used = 0, next = null;  // points of this frame; the frame after it
  async function room_for(points) {
    while (used && used + points > A_FRAME) await (next ||= new Promise(done => requestAnimationFrame(() => { used = 0; next = null; done(); })));
    used += points;
  }

  return {
    comes(texture, bytes, is_colour) {
      const picture = { texture, is_colour };
      picture.is_there = unpack(bytes, picture, false).catch(e => console.warn("a picture could not be read", e));
      asked.push(picture);
    },
    // What has been asked for since the last time, in its order; and all of them are there once this is done.
    take() { const taken = asked; asked = []; return taken; },
    are_there: pictures => Promise.all(pictures.map(p => p.is_there)),

    // The full ones, for the first pictures of the list. is_smooth: a match is being played. Returned: how many there were.
    async sharpen(pictures, file, is_smooth) {
      const count = new DataView(file.buffer, file.byteOffset).getUint32(0, true), table = new DataView(file.buffer, file.byteOffset + 4, 8 * count);
      const start = 4 + 8 * count, order = pictures.slice(0, count).map((picture, i) => ({ picture, at: start + table.getUint32(8 * i, true), size: table.getUint32(8 * i + 4, true) }));
      const worker = async () => {
        for (let one; (one = order.shift()); ) {
          await one.picture.is_there;
          await unpack(file.subarray(one.at, one.at + one.size), one.picture, is_smooth).catch(() => {}); // then the small one stays
        }
      };
      await Promise.all(Array.from({ length: AT_ONCE }, worker));
    },
    count: file => new DataView(file.buffer, file.byteOffset).getUint32(0, true),
  };
})();
