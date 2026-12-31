// Original synthetic research test. Compile in the pinned OpenSix test project.
using System.Numerics;
using OpenSix.Core.Formats.Gta6;
using OpenSix.Core.Formats.Gta6.Port;
using OpenSix.Core.Formats.Gtav;

namespace OpenSix.Core.Tests;

public sealed class ViceWalkerTwoRoomProbe
{
    [Fact]
    public void SyntheticInteriorIntermediateAndCollisionRoundTrip()
    {
        var positions = new List<Vector3>();
        var indices = new List<int>();
        void Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d)
        {
            int i = positions.Count;
            positions.AddRange([a, b, c, d]);
            indices.AddRange([i, i + 1, i + 2, i, i + 2, i + 3]);
        }
        // Two adjacent rooms, with an open 2 m wide x 2 m high doorway at X=0.
        Quad(new(-4,-3,0), new(0,-3,0), new(0,3,0), new(-4,3,0));
        Quad(new(0,-3,0), new(4,-3,0), new(4,3,0), new(0,3,0));
        Quad(new(-4,-3,0), new(-4,3,0), new(-4,3,3), new(-4,-3,3));
        Quad(new(4,3,0), new(4,-3,0), new(4,-3,3), new(4,3,3));
        Quad(new(-4,-3,0), new(4,-3,0), new(4,-3,3), new(-4,-3,3));
        Quad(new(4,3,0), new(-4,3,0), new(-4,3,3), new(4,3,3));
        Quad(new(0,-3,0), new(0,-1,0), new(0,-1,3), new(0,-3,3));
        Quad(new(0,1,0), new(0,3,0), new(0,3,3), new(0,1,3));
        Quad(new(0,-1,2), new(0,1,2), new(0,1,3), new(0,-1,3));
        using var stream = new MemoryStream();
        using var writer = new BinaryWriter(stream);
        byte[] pixels = [.. Enumerable.Repeat(new byte[] { 160, 120, 80, 255 }, 256).SelectMany(p => p)];
        writer.Write(pixels);
        foreach (var p in positions)
        {
            foreach (float f in new[] { p.X, p.Y, p.Z, 0f, 0f, 1f, 0f, 0f })
                writer.Write(f);
        }
        foreach (int i in indices) writer.Write(i);
        var map = new Dictionary<string, Gta6ObjectModelFile.ExportMap> { ["colour"] = new(0, 16, 16) };
        var export = new Gta6ObjectModelFile.Export(
            [new("synthetic", "opaque", false, map)],
            [new(0, pixels.Length, positions.Count, indices.Count / 3)], [], [8, 6, 3], ["two_room"], false);
        Drawable intermediate = Gta6ObjectModelFile.Build(export, stream.ToArray());
        Assert.Equal(indices.Count / 3, intermediate.Lods[0].Sum(g => g.Indices.Length / 3));
        Assert.Single(intermediate.EmbeddedTextures!.Textures);

        var builder = new Gta6ResourceBuilder();
        var root = builder.System(0xE0);
        var pageMap = builder.System(0x20);
        root.Link(0x08, pageMap);
        var bound = Gta6ObjectCollision.Build(builder,
            new[] { (positions.ToArray(), indices.Select(i => (ushort)i).ToArray()) });
        Assert.NotNull(bound);
        root.Link(0xC8, bound!);
        var (data, flags) = builder.Build(pageMap);
        var resource = new Gta6Resource(data, flags);
        var read = CollisionBound.ReadGta6(resource, 0x5000_0000UL | (ulong)resource.PointerAt(0xC8));
        Assert.Equal(indices.Count / 3, read.Children.Sum(c => c.Bound.Polygons.Count));
        Assert.Equal(-4f, read.BoundsMin.X, 2);
        Assert.Equal(4f, read.BoundsMax.X, 2);
    }
}
