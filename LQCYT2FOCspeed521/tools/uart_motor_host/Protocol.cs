using System;
using System.Collections.Generic;

namespace UartMotorHost
{
    internal sealed class MotorStatus
    {
        public byte Sequence;
        public byte Mode;
        public byte Result;
        public ulong Fault;
        public float Position;
        public float Velocity;
        public float Iq;
    }

    internal static class Protocol
    {
        public const byte MotorId = 0x56;
        public const byte StopMode = 0;
        public const byte MitMode = 5;
        public const int CommandLength = 30;
        public const int StatusLength = 31;

        public static ushort Crc(byte[] data, int offset, int count)
        {
            ushort crc = 0xFFFF;
            for (int i = offset; i < offset + count; i++)
            {
                crc ^= (ushort)(data[i] << 8);
                for (int bit = 0; bit < 8; bit++)
                    crc = (ushort)((crc & 0x8000) != 0 ? (crc << 1) ^ 0x1021 : crc << 1);
            }
            return crc;
        }

        public static bool Finite(float value)
        {
            return !float.IsNaN(value) && !float.IsInfinity(value);
        }

        public static byte[] Command(byte seq, byte mode, float q, float dq, float kp, float kd, float iq)
        {
            if (mode != StopMode && mode != MitMode) throw new ArgumentOutOfRangeException("mode");
            if (!Finite(q) || !Finite(dq) || !Finite(kp) || !Finite(kd) || !Finite(iq) ||
                kp < 0 || kp > 10 || kd < 0 || kd > 1 || Math.Abs(dq) > 5 || Math.Abs(iq) > 1)
                throw new ArgumentOutOfRangeException("command", "Parameter outside firmware limits");
            byte[] frame = new byte[CommandLength];
            frame[0] = 0xA5; frame[1] = 0x5A; frame[2] = 1; frame[3] = 1;
            frame[4] = seq; frame[5] = 22; frame[6] = MotorId; frame[7] = mode;
            PutFloat(frame, 8, q); PutFloat(frame, 12, dq); PutFloat(frame, 16, kp);
            PutFloat(frame, 20, kd); PutFloat(frame, 24, iq);
            ushort crc = Crc(frame, 2, 26);
            frame[28] = (byte)crc; frame[29] = (byte)(crc >> 8);
            return frame;
        }

        private static void PutFloat(byte[] frame, int offset, float value)
        {
            byte[] raw = BitConverter.GetBytes(value);
            if (!BitConverter.IsLittleEndian) Array.Reverse(raw);
            Buffer.BlockCopy(raw, 0, frame, offset, 4);
        }

        private static float GetFloat(byte[] frame, int offset)
        {
            byte[] raw = new byte[4];
            Buffer.BlockCopy(frame, offset, raw, 0, 4);
            if (!BitConverter.IsLittleEndian) Array.Reverse(raw);
            return BitConverter.ToSingle(raw, 0);
        }

        public static bool TryStatus(byte[] frame, out MotorStatus status)
        {
            status = null;
            if (frame == null || frame.Length != StatusLength || frame[0] != 0xA5 ||
                frame[1] != 0x5A || frame[2] != 1 || frame[3] != 0x81 ||
                frame[5] != 23 || frame[6] != MotorId ||
                (frame[7] != StopMode && frame[7] != MitMode)) return false;
            ushort crc = Crc(frame, 2, 27);
            if (frame[29] != (byte)crc || frame[30] != (byte)(crc >> 8)) return false;
            MotorStatus decoded = new MotorStatus();
            decoded.Sequence = frame[4]; decoded.Mode = frame[7]; decoded.Result = frame[8];
            for (int i = 0; i < 8; i++) decoded.Fault |= (ulong)frame[9 + i] << (8 * i);
            decoded.Position = GetFloat(frame, 17);
            decoded.Velocity = GetFloat(frame, 21);
            decoded.Iq = GetFloat(frame, 25);
            if (!Finite(decoded.Position) || !Finite(decoded.Velocity) || !Finite(decoded.Iq)) return false;
            status = decoded;
            return true;
        }
    }

    internal sealed class StatusParser
    {
        private readonly List<byte> pending = new List<byte>();

        public void Reset() { pending.Clear(); }

        public void Feed(byte[] bytes, int count, Action<MotorStatus> onStatus)
        {
            for (int i = 0; i < count; i++) pending.Add(bytes[i]);
            while (pending.Count >= 2)
            {
                if (pending[0] != 0xA5 || pending[1] != 0x5A)
                {
                    pending.RemoveAt(0);
                    continue;
                }
                if (pending.Count < 6) break;
                if (pending[2] != 1 || pending[3] != 0x81 || pending[5] != 23)
                {
                    pending.RemoveAt(0);
                    continue;
                }
                if (pending.Count < Protocol.StatusLength) break;
                byte[] frame = pending.GetRange(0, Protocol.StatusLength).ToArray();
                MotorStatus status;
                if (Protocol.TryStatus(frame, out status))
                {
                    pending.RemoveRange(0, Protocol.StatusLength);
                    onStatus(status);
                }
                else pending.RemoveAt(0);
            }
        }
    }
}
