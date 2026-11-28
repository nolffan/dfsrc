# Delta Force: Black Hawk Down and Team Sabre, built from source.
#
#   make retail   install the retail game from your two disc images (once),
#                 and check it
#   make help     everything else
#
# Needs only docker on the host, the submodules (`git submodule update
# --init`): ext/toolchains/, the compilers (ext/toolchains/README.md);
# ext/tools/, the reconstruction tools -- and your own images of the two
# discs, in isos/ (or DFSRC_ISOS=<dir>), from which `make retail` installs
# the retail game (build/discs.py). Every step runs in a throwaway container
# of the image docker/Dockerfile describes, with this checkout mounted at
# /repo, as you.

IMAGE     ?= dfsrc-build
CONTAINER ?= dfsrc-build

# Your disc images, if they are not in isos/: DFSRC_ISOS=<directory>
# (mounted read-only). DFSRC_IMAGE_CHECK=0 accepts images that are not in
# isos/SHA256SUMS (every installed file is still checked).
DFSRC_ISOS ?=
ISO_MOUNT := $(if $(DFSRC_ISOS),-v $(abspath $(DFSRC_ISOS)):/isos:ro -e DFSRC_ISOS=/isos)

DOCKER_RUN = docker run --rm --init --name $(CONTAINER) \
	-u $(shell id -u):$(shell id -g) -e HOME=/tmp/home \
	$(if $(DFSRC_IMAGE_CHECK),-e DFSRC_IMAGE_CHECK=$(DFSRC_IMAGE_CHECK)) \
	$(if $(DFSRC_SKIP_RETAIL_CHECK),-e DFSRC_SKIP_RETAIL_CHECK=$(DFSRC_SKIP_RETAIL_CHECK)) \
	-v $(CURDIR):/repo -w /repo $(ISO_MOUNT) $(IMAGE)

.PHONY: all image retail retail-list reference progress progress-update progress-ci \
	check-tools shell clean distclean help

all: retail

help:
	@echo "make retail     install the retail game, Black Hawk Down with Team Sabre over it,"
	@echo "                from your two disc images in isos/ into out/retail/dfbhd-ts-usa/"
	@echo "                (once; game/ is the game, cd/ the movies it plays from the disc),"
	@echo "                and check it against build/retail-files.txt"
	@echo "make retail-list  write build/retail-files.txt again from the disc images"
	@echo "                (build/discs.py scan; only when what the install takes changes)"
	@echo "make reference  copy the retail binaries and their function tables into out/reference/"
	@echo "make progress   score the build against the retail binaries; fails if a"
	@echo "                function recorded in progress/identical.txt stops matching"
	@echo "make progress-update  record the score in progress/ and README.md"
	@echo "make progress-ci  the check without the retail game: the build against"
	@echo "                progress/hashes/ (finds no new matches)"
	@echo "make shell      a shell in the build container"
	@echo "make image      (re)build the docker image $(IMAGE)"
	@echo "make clean      remove out/ (and with it the installed retail game)"
	@echo "make distclean  clean, and remove the docker image too"
	@echo
	@echo "Variables: DFSRC_ISOS=<dir> (your disc images, if not in isos/)"
	@echo "           DFSRC_IMAGE_CHECK=0 (accept images not in isos/SHA256SUMS)"
	@echo "           IMAGE_BUILD=0 (use the docker image as it is, as CI does)"

# IMAGE_BUILD=0: use $(IMAGE) as it is.
IMAGE_BUILD ?= 1
image:
ifeq ($(IMAGE_BUILD),0)
	@docker image inspect $(IMAGE) >/dev/null 2>&1 || \
	  { echo "error: IMAGE_BUILD=0, but there is no docker image $(IMAGE)" >&2; exit 1; }
else
	@docker build -q -t $(IMAGE) docker/ >/dev/null || \
	  { echo "error: could not build the docker image (docker/Dockerfile)" >&2; exit 1; }
endif
	@echo "== docker image $(IMAGE) ready"

# The retail game the build takes its data from (build/retail.sh): installed
# from your disc images (isos/, or DFSRC_ISOS) by build/discs.py the first
# time, checked against build/retail-files.txt every time.
retail: image
	@$(DOCKER_RUN) bash -c 'source build/retail.sh && retail_install && retail_verify'

retail-list: image
	$(DOCKER_RUN) python3 build/discs.py scan

reference: check-tools retail
	$(DOCKER_RUN) bash build/reference.sh

# The scoreboard (build/progress.sh, progress/README.md). COMPLETE=1,
# COVERED=1: the stricter checks; ACCEPT_LOSSES=1: record a run that lost
# functions.
progress: check-tools retail
	$(DOCKER_RUN) bash -c '$(if $(COMPLETE),COMPLETE=1) $(if $(COVERED),COVERED=1) bash build/progress.sh check'

progress-update: check-tools retail
	$(DOCKER_RUN) bash -c '$(if $(ACCEPT_LOSSES),ACCEPT_LOSSES=1) bash build/progress.sh update'

progress-ci: check-tools image
	$(DOCKER_RUN) bash build/progress.sh ci

check-tools:
	@[ -f ext/tools/progress.py ] || { echo "error: ext/tools/ is empty -- run git submodule update --init" >&2; exit 1; }

shell: image
	docker run --rm -it --init -u $(shell id -u):$(shell id -g) -e HOME=/tmp/home \
	  -v $(CURDIR):/repo -w /repo $(ISO_MOUNT) $(IMAGE) bash

clean:
	rm -rf out/

distclean: clean
	-docker rmi $(IMAGE)
