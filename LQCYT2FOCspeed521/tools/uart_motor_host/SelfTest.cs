using System;
using System.Collections.Generic;
using System.Text;

namespace UartMotorHost
{
    internal static class SelfTest
    {
        private static void Check(bool condition, string name)
        {
            if (!condition) throw new Exception("Self-test failed: " + name);
        }

        private static byte[] Status(byte seq)
        {
            byte[] f = new byte[31];
            f[0] = 0xA5; f[1] = 0x5A; f[2] = 1; f[3] = 0x81; f[4] = seq; f[5] = 23;
            f[6] = 0x56; f[7] = 5; f[8] = 0;
            for (int i = 0; i < 8; i++) f[9 + i] = (byte)(8 - i);
            Buffer.BlockCopy(BitConverter.GetBytes(1.0f), 0, f, 17, 4);
            Buffer.BlockCopy(BitConverter.GetBytes(-2.0f), 0, f, 21, 4);
            Buffer.BlockCopy(BitConverter.GetBytes(0.5f), 0, f, 25, 4);
            ushort crc = Protocol.Crc(f, 2, 27);
            f[29] = (byte)crc; f[30] = (byte)(crc >> 8);
            return f;
        }

        public static int Run()
        {
            try
            {
                Check(Protocol.Crc(Encoding.ASCII.GetBytes("123456789"), 0, 9) == 0x29B1, "CRC vector");
                byte[] cmd = Protocol.Command(254, 5, 0.04f, 0, 4, 0.2f, 0);
                Check(cmd.Length == 30 && cmd[0] == 0xA5 && cmd[1] == 0x5A &&
                    cmd[4] == 254 && cmd[5] == 22 && cmd[6] == 0x56 && cmd[7] == 5,
                    "command layout");
                Check(BitConverter.ToString(cmd).Replace("-", "") ==
                    "A55A0101FE1656050AD7233D0000000000008040CDCC4C3E00000000C004",
                    "firmware command golden frame");
                Check(Protocol.Crc(cmd, 2, 26) == (ushort)(cmd[28] | (cmd[29] << 8)), "command CRC");
                Check(Protocol.Command(255, 0, 0, 0, 0, 0, 0)[4] == 255 &&
                    Protocol.Command(0, 0, 0, 0, 0, 0, 0)[4] == 0, "sequence wrap");
                bool rejected = false;
                try { Protocol.Command(1, 5, 0, 0, float.NaN, 0, 0); }
                catch (ArgumentOutOfRangeException) { rejected = true; }
                Check(rejected, "NaN reject");
                rejected = false;
                try { Protocol.Command(1, 5, 0, 0, 10.1f, 0, 0); }
                catch (ArgumentOutOfRangeException) { rejected = true; }
                Check(rejected, "range reject");

                byte[] status = Status(254);
                Check(BitConverter.ToString(status).Replace("-", "") ==
                    "A55A0181FE1756050008070605040302010000803F000000C00000003F8E1E",
                    "firmware status golden frame");
                MotorStatus decoded;
                Check(Protocol.TryStatus(status, out decoded) && decoded.Sequence == 254 &&
                    decoded.Fault == 0x0102030405060708UL && decoded.Position == 1 &&
                    decoded.Velocity == -2 && decoded.Iq == 0.5f, "status layout");
                byte[] bad = (byte[])status.Clone(); bad[17] ^= 1;
                Check(!Protocol.TryStatus(bad, out decoded), "bad CRC");
                bad = (byte[])status.Clone(); bad[6] = 0x57;
                Check(!Protocol.TryStatus(bad, out decoded), "wrong motor ID");
                bad = (byte[])status.Clone(); bad[5] = 255;
                Check(!Protocol.TryStatus(bad, out decoded), "wrong length");
                bad = (byte[])status.Clone();
                Buffer.BlockCopy(BitConverter.GetBytes(float.PositiveInfinity), 0, bad, 17, 4);
                ushort crc = Protocol.Crc(bad, 2, 27); bad[29] = (byte)crc; bad[30] = (byte)(crc >> 8);
                Check(!Protocol.TryStatus(bad, out decoded), "nonfinite status");

                StatusParser parser = new StatusParser();
                List<MotorStatus> received = new List<MotorStatus>();
                byte[] noise = { 0xA5, 0x11, 0xA5, 0xA5, 0x5A, 1, 0x81, 9, 255 };
                parser.Feed(noise, noise.Length, received.Add);
                parser.Feed(bad, bad.Length, received.Add);
                parser.Feed(status, 7, received.Add);
                Check(received.Count == 0, "partial frame");
                byte[] tail = new byte[status.Length - 7];
                Buffer.BlockCopy(status, 7, tail, 0, tail.Length);
                parser.Feed(tail, tail.Length, received.Add);
                Check(received.Count == 1 && received[0].Sequence == 254, "resync");
                Console.WriteLine("UART host protocol self-test: PASS");
                return 0;
            }
            catch (Exception ex)
            {
                Console.Error.WriteLine(ex.Message);
                return 1;
            }
        }
    }
}
