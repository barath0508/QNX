#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/resmgr.h>

#define DEVICE_NAME "/dev/myread"

static char device_data[] =
    "Hello from QNX Character Device\n";

int io_read(resmgr_context_t *ctp,
            io_read_t *msg,
            RESMGR_OCB_T *ocb)
{
    int nbytes;
    int nleft;
    int status;

    status = iofunc_read_verify(ctp, msg, ocb, NULL);

    if (status != EOK)
        return status;

    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE)
        return ENOSYS;

    if (ocb->offset >= strlen(device_data)) {
        _IO_SET_READ_NBYTES(ctp, 0);
        return _RESMGR_NPARTS(0);
    }

    nleft = strlen(device_data) - ocb->offset;

    nbytes = _IO_READ_GET_NBYTES(msg);

    if (nbytes > nleft)
        nbytes = nleft;

    if (nbytes > 0) {
        SETIOV(ctp->iov,
               device_data + ocb->offset,
               nbytes);

        _IO_SET_READ_NBYTES(ctp, nbytes);

        ocb->offset += nbytes;

        ocb->attr->flags |= IOFUNC_ATTR_ATIME;

        return _RESMGR_NPARTS(1);
    }

    _IO_SET_READ_NBYTES(ctp, 0);

    return _RESMGR_NPARTS(0);
}

int main()
{
    dispatch_t *dpp;
    dispatch_context_t *ctp;

    resmgr_attr_t attr;
    iofunc_attr_t ioattr;

    resmgr_connect_funcs_t connect_func;
    resmgr_io_funcs_t io_func;

    dpp = dispatch_create();

    if (dpp == NULL) {
        perror("dispatch_create");
        return EXIT_FAILURE;
    }

    memset(&attr, 0, sizeof(attr));

    attr.nparts_max = 1;
    attr.msg_max_size = 2048;

    iofunc_func_init(_RESMGR_CONNECT_NFUNCS,
                     &connect_func,
                     _RESMGR_IO_NFUNCS,
                     &io_func);

    io_func.read = io_read;

    iofunc_attr_init(&ioattr,
                     S_IFCHR | 0666,
                     NULL,
                     NULL);

    ioattr.nbytes = strlen(device_data);

    if (resmgr_attach(dpp,
                      &attr,
                      DEVICE_NAME,
                      _FTYPE_ANY,
                      0,
                      &connect_func,
                      &io_func,
                      &ioattr) == -1) {

        perror("resmgr_attach");
        dispatch_destroy(dpp);
        return EXIT_FAILURE;
    }

    printf("Character Device Resource Manager Started\n");
    printf("Device: %s\n", DEVICE_NAME);

    ctp = dispatch_context_alloc(dpp);

    if (ctp == NULL) {
        perror("dispatch_context_alloc");
        dispatch_destroy(dpp);
        return EXIT_FAILURE;
    }

    while (1) {

        ctp = dispatch_block(ctp);

        if (ctp == NULL) {
            perror("dispatch_block");
            break;
        }

        dispatch_handler(ctp);
    }

    if (ctp != NULL)
        dispatch_context_free(ctp);

    dispatch_destroy(dpp);

    return 0;
}
