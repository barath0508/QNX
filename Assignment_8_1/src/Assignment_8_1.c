#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/resmgr.h>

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
        return 1;
    }

    memset(&attr, 0, sizeof(attr));

    attr.nparts_max = 1;
    attr.msg_max_size = 2048;

    iofunc_func_init(_RESMGR_CONNECT_NFUNCS,
                     &connect_func,
                     _RESMGR_IO_NFUNCS,
                     &io_func);

    iofunc_attr_init(&ioattr, S_IFCHR | 0666, NULL, NULL);

    if (resmgr_attach(dpp, &attr, "/dev/mydevice",
                      _FTYPE_ANY, 0,
                      &connect_func, &io_func,
                      &ioattr) == -1) {

        perror("resmgr_attach");
        dispatch_destroy(dpp);
        return 1;
    }

    printf("Character Device Started\n");
    printf("Device: /dev/mydevice\n");

    ctp = dispatch_context_alloc(dpp);

    if (ctp == NULL) {
        perror("dispatch_context_alloc");
        dispatch_destroy(dpp);
        return 1;
    }

    while (1) {

        ctp = dispatch_block(ctp);

        if (ctp == NULL) {
            perror("dispatch_block");
            break;
        }

        dispatch_handler(ctp);
    }

    dispatch_context_free(ctp);
    dispatch_destroy(dpp);

    return 0;
}
