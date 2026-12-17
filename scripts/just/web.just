web-dev:
    pnpm --dir web dev

web-lan:
    pnpm --dir web dev -- --host 0.0.0.0

web-build:
    pnpm --dir web build

web-icons:
    rm -rf web/public/icons web/public/brand
    mkdir -p web/public/icons web/public/brand
    cp -r build/_deps/qlementine-icons-src/sources/resources/icons/* web/public/icons/
    cp -r assets/icons/* web/public/brand/
