// ddc.c — minimal DDC/CI tool for Android TV boxes (static aarch64 build)
// usage: ddc get <vcp> | ddc set <vcp> <value> | ddc info
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define I2C_RDWR 0x0707
struct i2c_msg {
    unsigned short addr;
    unsigned short flags;
    unsigned short len;
    unsigned char *buf;
};
struct i2c_rdwr_ioctl_data {
    struct i2c_msg *msgs;
    unsigned int nmsgs;
};
#define I2C_M_RD 0x0001

#define DDC_ADDR 0x37
#define SRC 0x51
#define DST 0x6E

static int fd = -1;

static unsigned char xor_all(const unsigned char *b, int n) {
    unsigned char c = 0;
    for (int i = 0; i < n; i++) c ^= b[i];
    return c;
}

static int wr(const unsigned char *buf, int len) {
    struct i2c_msg m = {DDC_ADDR, 0, (unsigned short)len, (unsigned char *)buf};
    struct i2c_rdwr_ioctl_data d = {&m, 1};
    return ioctl(fd, I2C_RDWR, &d);
}

static int rd(unsigned char *buf, int len) {
    struct i2c_msg m = {DDC_ADDR, I2C_M_RD, (unsigned short)len, buf};
    struct i2c_rdwr_ioctl_data d = {&m, 1};
    return ioctl(fd, I2C_RDWR, &d);
}

/* returns 0 ok, -1 write failed, -2 read failed, -3 bad checksum/format */
static int ddc_get(unsigned char vcp, int *cur, int *max, int *type, int *result) {
    unsigned char req[6] = {DST, SRC, 0x82, vcp, 0x00, 0};
    req[5] = xor_all(req, 5);
    if (wr(req, 6) < 0) return -1;
    usleep(60000);
    unsigned char r[11];
    memset(r, 0, sizeof r);
    if (rd(r, 11) < 0) return -2;
    if (r[0] != DST || r[2] != 0x02) return -3;
    if (r[10] != xor_all(r, 10)) return -3;
    *result = r[3];
    *type = r[5];
    *max = (r[6] << 8) | r[7];
    *cur = (r[8] << 8) | r[9];
    return 0;
}

static int ddc_set(unsigned char vcp, int val) {
    unsigned char req[8] = {DST, SRC, 0x84, 0x03, vcp, (unsigned char)(val >> 8),
                            (unsigned char)(val & 0xff), 0};
    req[7] = xor_all(req, 7);
    if (wr(req, 8) < 0) return -1;
    usleep(60000);
    /* reply is optional; drain it so the next command starts clean */
    unsigned char r[11];
    memset(r, 0, sizeof r);
    rd(r, 11);
    return 0;
}

int main(int argc, char **argv) {
    const char *bus = "/dev/i2c-8";
    int a = 1;
    if (a + 1 < argc && strcmp(argv[a], "-b") == 0) {
        bus = argv[a + 1];
        a += 2;
    }
    if (a >= argc) {
        fprintf(stderr, "usage: %s [-b /dev/i2c-N] get <vcp> | set <vcp> <val> | info\n", argv[0]);
        return 2;
    }

    fd = open(bus, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "open %s: %s\n", bus, strerror(errno));
        return 1;
    }

    const char *cmd = argv[a++];
    if (strcmp(cmd, "func") == 0) {
        unsigned long f = 0;
        if (ioctl(fd, 0x0705, &f) < 0) { perror("I2C_FUNCS"); return 1; }
        printf("functionality=0x%lx\n", f);
        printf("  I2C_FUNC_I2C=%d\n", !!(f & 0x00000001));
        printf("  SMBUS_READ_BYTE=%d SMBUS_WRITE_BYTE=%d\n", !!(f & 0x00000002), !!(f & 0x00000004));
        printf("  SMBUS_READ_BYTE_DATA=%d SMBUS_WRITE_BYTE_DATA=%d\n", !!(f & 0x00000008), !!(f & 0x00000010));
        printf("  SMBUS_BLOCK=%d EMUL=%d\n", !!(f & 0x00010000), !!(f & 0x08000000));
        return 0;
    }
    if (strcmp(cmd, "read") == 0) {
        if (a + 1 >= argc) { fprintf(stderr, "read <addr> <len>\n"); return 2; }
        int addr = (int)strtol(argv[a], NULL, 0);
        int len = (int)strtol(argv[a + 1], NULL, 0);
        unsigned char buf[256]; memset(buf, 0, sizeof buf);
        struct i2c_msg m = {(unsigned short)addr, I2C_M_RD, (unsigned short)len, buf};
        struct i2c_rdwr_ioctl_data d = {&m, 1};
        if (ioctl(fd, I2C_RDWR, &d) < 0) { perror("raw read"); return 1; }
        for (int i = 0; i < len; i++) printf("%02X%s", buf[i], (i%16==15)?"\n":" ");
        printf("\n");
        return 0;
    }
    if (strcmp(cmd, "w") == 0) {
        if (a + 1 >= argc) { fprintf(stderr, "w <addr> <byte>...\n"); return 2; }
        int addr = (int)strtol(argv[a++], NULL, 0);
        unsigned char buf[32]; int n = 0;
        while (a < argc && n < 32) buf[n++] = (unsigned char)strtol(argv[a++], NULL, 0);
        struct i2c_msg m = {(unsigned short)addr, 0, (unsigned short)n, buf};
        struct i2c_rdwr_ioctl_data d = {&m, 1};
        if (ioctl(fd, I2C_RDWR, &d) < 0) { perror("raw write"); return 1; }
        printf("ok\n"); return 0;
    }
    if (strcmp(cmd, "getc") == 0) {
        if (a >= argc) { fprintf(stderr, "getc <vcp>\n"); return 2; }
        int vcp = (int)strtol(argv[a], NULL, 0);
        unsigned char req[6] = {DST, SRC, 0x82, (unsigned char)vcp, 0x00, 0};
        req[5] = xor_all(req, 5);
        unsigned char r[11]; memset(r, 0, sizeof r);
        struct i2c_msg m[2];
        m[0].addr = DDC_ADDR; m[0].flags = 0; m[0].len = 6; m[0].buf = req;
        m[1].addr = DDC_ADDR; m[1].flags = I2C_M_RD; m[1].len = 11; m[1].buf = r;
        struct i2c_rdwr_ioctl_data d = {m, 2};
        if (ioctl(fd, I2C_RDWR, &d) < 0) { perror("combined"); return 1; }
        for (int i = 0; i < 11; i++) printf("%02X ", r[i]);
        printf("\n");
        return 0;
    }
    if (strcmp(cmd, "info") == 0) {
        const struct { int vcp; const char *name; } list[] = {
            {0x10, "brightness"}, {0x12, "contrast"}, {0x14, "color preset"},
            {0x60, "input source"}, {0xD6, "power mode"}, {0x62, "volume"}};
        for (unsigned i = 0; i < sizeof list / sizeof list[0]; i++) {
            int cur, max, type, res;
            int rc = ddc_get(list[i].vcp, &cur, &max, &type, &res);
            if (rc == 0)
                printf("0x%02X %-12s cur=%-5d max=%-5d type=%d result=%d\n",
                       list[i].vcp, list[i].name, cur, max, type, res);
            else
                printf("0x%02X %-12s rc=%d\n", list[i].vcp, list[i].name, rc);
            usleep(50000);
        }
        return 0;
    }

    if (a >= argc) {
        fprintf(stderr, "missing vcp code\n");
        return 2;
    }
    int vcp = (int)strtol(argv[a++], NULL, 0);

    if (strcmp(cmd, "get") == 0) {
        for (int tries = 0; tries < 3; tries++) {
            int cur, max, type, res;
            int rc = ddc_get((unsigned char)vcp, &cur, &max, &type, &res);
            if (rc == 0) {
                printf("0x%02X cur=%d max=%d type=%d result=%d\n", vcp, cur, max, type, res);
                return 0;
            }
            if (tries == 2) {
                fprintf(stderr, "get 0x%02X failed: rc=%d (%s)\n", vcp, rc, strerror(errno));
            }
            usleep(80000);
        }
        return 1;
    }

    if (strcmp(cmd, "set") == 0) {
        if (a >= argc) {
            fprintf(stderr, "missing value\n");
            return 2;
        }
        int val = (int)strtol(argv[a++], NULL, 0);
        for (int tries = 0; tries < 3; tries++) {
            if (ddc_set((unsigned char)vcp, val) == 0) {
                printf("set 0x%02X = %d ok\n", vcp, val);
                return 0;
            }
            usleep(80000);
        }
        fprintf(stderr, "set 0x%02X failed: %s\n", vcp, strerror(errno));
        return 1;
    }

    fprintf(stderr, "unknown command %s\n", cmd);
    return 2;
}
