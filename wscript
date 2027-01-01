from base64 import b64encode
from pathlib import Path
import json
import shutil

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    # Config pages are validated before the normal build tasks run.
    # Embed the actual sprite sheet so the settings preview works offline.
    template = Path('src/settings.html').read_text(encoding='utf-8')
    art = Path('resources/classico.png').read_bytes()
    page = template.replace('CLASSICO_ART', b64encode(art).decode('ascii'))
    # One layout definition drives both the phone preview and the native face.
    layouts = json.loads(Path('src/layouts.json').read_text())
    page = page.replace('CLASSICO_LAYOUTS', json.dumps(layouts))
    Path('build/settings.html').write_text(page, encoding='utf-8')
    fields = list(layouts['gabbro'])
    lines = ['typedef struct { int16_t ' + ', '.join(fields) + '; } Layout;']
    for model, layout in layouts.items():
        assert set(layout) == set(fields)
        values = ', '.join(str(layout[key]) for key in fields)
        lines.append('static const Layout %s = { %s };' % (model, values))
    header = Path('build/include/layouts.auto.h')
    header.parent.mkdir(exist_ok=True)
    header.write_text('\n'.join(lines) + '\n')
    ctx.load('pebble_sdk')


def build(ctx):
    # The Pebble locker uses one screenshot per PBW, shared by every platform.
    screenshot = Path('preview/medium.png').read_bytes()
    images = {'screenshot': 'data:image/png;base64,' + b64encode(screenshot).decode('ascii')}
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.all_envs[platform].PROJECT_INFO['images'] = images
    ctx.load('pebble_sdk')
    # The generated layout header is written during configure, outside Waf's task graph.
    ctx.add_manual_dependency('src/c/main.c', ctx.path.find_resource('src/layouts.json'))
    default_env = ctx.env
    binaries = []
    for platform in default_env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_build(source=ctx.path.ant_glob('src/c/**/*.c'), target=app_elf, bin_type='app')
        binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = default_env
    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries,
                   js=ctx.path.ant_glob('src/pkjs/**/*.js'),
                   js_entry_file='src/pkjs/index.js')
    # Keep the directory-named bundle for "pebble install" and a stable name
    # for sharing with the phone regardless of the checkout directory.
    ctx.add_post_fun(copy_phone_bundle)


def copy_phone_bundle(ctx):
    source = Path(ctx.bldnode.abspath()) / ctx.env.BUNDLE_NAME
    target = source.with_name('Classico.pbw')
    if not target.exists() or not target.samefile(source):
        shutil.copyfile(source, target)
