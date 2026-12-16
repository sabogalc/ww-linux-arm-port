"""Real SDL2 + production controller integration, including CRC/generic remapping.

No GPU, game or physical controller is used. SDL 2.24+ is needed only for the
named virtual-device test fixture. Prefer official development headers; the
fallback has public ABI declarations only and does NOT implement/mock SDL.
"""
# SPDX-License-Identifier: GPL-3.0-only
import ctypes as C
import ctypes.util
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FIELDS = ',retrogame_joypad,a:b1,b:b0,back:b8,dpdown:b14,dpleft:b15,dpright:b16,dpup:b13,leftshoulder:b4,leftstick:b11,lefttrigger:b6,leftx:a0,lefty:a1,rightshoulder:b5,rightstick:b12,righttrigger:b7,start:b9,x:b2,y:b3,platform:Linux,'

class GUID(C.Structure):
    _fields_ = [('data', C.c_uint8 * 16)]

class VirtualDesc(C.Structure):
    _fields_ = [(key, C.c_uint16) for key in ('version','type','naxes','nbuttons','nhats','vendor_id','product_id','padding')] + [(key, C.c_uint32) for key in ('button_mask','axis_mask')] + [('name',C.c_char_p)] + [(key,C.c_void_p) for key in ('userdata','Update','SetPlayerIndex','Rumble','RumbleTriggers','SetLED','SendEffect')]

class ProductionInputTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        library = ctypes.util.find_library('SDL2-2.0') or ctypes.util.find_library('SDL2')
        if not library or not shutil.which('g++'):
            raise unittest.SkipTest('SDL2 runtime and g++ are required')
        cls.s = C.CDLL(library)
        if not hasattr(cls.s, 'SDL_JoystickAttachVirtualEx'):
            raise unittest.SkipTest('Named CRC-bearing virtual-device fixture requires SDL 2.24+')
        specs = {
            'SDL_Init': ([C.c_uint32],C.c_int), 'SDL_InitSubSystem': ([C.c_uint32],C.c_int),
            'SDL_Quit': ([],None), 'SDL_JoystickAttachVirtualEx': ([C.POINTER(VirtualDesc)],C.c_int),
            'SDL_JoystickDetachVirtual': ([C.c_int],C.c_int),
            'SDL_JoystickGetDeviceGUID': ([C.c_int],GUID),
            'SDL_JoystickGetGUIDString': ([GUID,C.c_char_p,C.c_int],None),
            'SDL_JoystickOpen': ([C.c_int],C.c_void_p), 'SDL_JoystickClose': ([C.c_void_p],None),
            'SDL_GameControllerOpen': ([C.c_int],C.c_void_p), 'SDL_GameControllerClose': ([C.c_void_p],None),
            'SDL_GameControllerAddMapping': ([C.c_char_p],C.c_int),
            'SDL_GameControllerMapping': ([C.c_void_p],C.c_void_p),
            'SDL_GameControllerGetJoystick': ([C.c_void_p],C.c_void_p),
            'SDL_GameControllerGetAxis': ([C.c_void_p,C.c_int],C.c_int16),
            'SDL_JoystickSetVirtualAxis': ([C.c_void_p,C.c_int,C.c_int16],C.c_int),
            'SDL_JoystickSetVirtualButton': ([C.c_void_p,C.c_int,C.c_uint8],C.c_int),
            'SDL_GameControllerUpdate': ([],None), 'SDL_free': ([C.c_void_p],None),
        }
        for name,(args,result) in specs.items():
            function = getattr(cls.s,name); function.argtypes=args; function.restype=result
        cls.temp = tempfile.TemporaryDirectory()
        output = Path(cls.temp.name)/'input.so'
        flags = []
        try:
            flags = shlex.split(subprocess.check_output(['pkg-config','--cflags','--libs','sdl2'],stderr=subprocess.DEVNULL,text=True))
            cls.headers = 'official development headers'
        except (OSError,subprocess.CalledProcessError):
            flags = ['-I'+str(ROOT/'tests/support/sdl2_abi'), '-l:'+library]
            cls.headers = 'test-only public ABI declarations (real SDL2 runtime)'
        # A developer may point this at R2's original controller source to verify
        # that the new regression fails before applying the fix.
        controllers = Path(os.environ.get('WW_TEST_CONTROLLER_SOURCE', str(ROOT/'vendor/starlet/src/host/controllers.cpp')))
        command = ['g++','-std=c++17','-shared','-fPIC','-Wall','-Wextra','-Werror','-pthread',
                   '-I'+str(ROOT/'src'),'-I'+str(ROOT/'vendor/starlet/include'),
                   str(ROOT/'tests/input_integration_bridge.cpp'),str(ROOT/'src/controller_mapping.cpp'),
                   str(ROOT/'src/controller_sdl.cpp'),str(controllers),str(ROOT/'vendor/starlet/src/host/pad.cpp'),
                   '-o',str(output)] + flags
        subprocess.run(command,check=True,capture_output=True)
        cls.bridge = C.CDLL(str(output))
        for name,args,result in [
            ('ww_test_prepare',[],C.c_int),('ww_test_create',[],C.c_void_p),
            ('ww_test_destroy',[C.c_void_p],None),('ww_test_sample',[C.c_void_p,C.POINTER(C.c_int)],C.c_int),
            ('ww_test_log',[],C.c_char_p),('ww_test_clear_log',[],None)]:
            fn=getattr(cls.bridge,name);fn.argtypes=args;fn.restype=result
        print('\nProduction input integration compiled with '+cls.headers,flush=True)

    @classmethod
    def tearDownClass(cls):
        cls.s.SDL_Quit(); cls.temp.cleanup()

    def setUp(self):
        self.keys = ('SDL_GAMECONTROLLERCONFIG','SDL_GAMECONTROLLERCONFIG_FILE','SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS',
                     'SDL_VIDEODRIVER','WW_CONTROLLER_PROFILE','WW_RIGHTX','WW_RIGHTY','WW_CONTROLLER_GUID')
        self.saved = {key:os.environ.get(key) for key in self.keys}
        os.environ.update(SDL_GAMECONTROLLERCONFIG='',SDL_GAMECONTROLLERCONFIG_FILE='',SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS='1',
                          SDL_VIDEODRIVER='dummy',WW_CONTROLLER_PROFILE='auto',WW_RIGHTX='auto',WW_RIGHTY='auto',WW_CONTROLLER_GUID='')
        self.s.SDL_Quit(); self.bridge.ww_test_clear_log()
        self.handle = None; self.joy = None; self.gc = None

    def tearDown(self):
        if self.handle: self.bridge.ww_test_destroy(self.handle)
        if self.gc: self.s.SDL_GameControllerClose(self.gc)
        if self.joy: self.s.SDL_JoystickClose(self.joy)
        self.s.SDL_Quit()
        for key,value in self.saved.items():
            if value is None: os.environ.pop(key,None)
            else: os.environ[key]=value

    def descriptor(self,axes):
        desc=VirtualDesc(); desc.version=1;desc.type=1;desc.naxes=axes;desc.nbuttons=17
        desc.vendor_id=0x484b;desc.product_id=0x1101;desc.name=b'retrogame_joypad'
        return desc

    def setup_device(self,axes=4,extra='',specific=False,prepare=True,profile='auto',x='auto',y='auto'):
        # Discover the named device's GUID, then start fresh and seed the generic
        # firmware map BEFORE attachment can generate SDL's default virtual map.
        self.desc=self.descriptor(axes)
        self.assertEqual(self.s.SDL_Init(0x2000),0)
        index=self.s.SDL_JoystickAttachVirtualEx(C.byref(self.desc)); self.assertGreaterEqual(index,0)
        buf=C.create_string_buffer(33)
        self.s.SDL_JoystickGetGUIDString(self.s.SDL_JoystickGetDeviceGUID(index),buf,33)
        raw=buf.value.decode(); self.assertNotEqual(raw[4:8],'0000')
        self.raw=raw;self.s.SDL_Quit()
        generic=raw[:4]+'0000'+raw[8:]
        self.original=(raw if specific else generic)+FIELDS+extra
        os.environ.update(SDL_GAMECONTROLLERCONFIG=self.original,WW_CONTROLLER_PROFILE=profile,WW_RIGHTX=x,WW_RIGHTY=y)
        if prepare: self.assertEqual(self.bridge.ww_test_prepare(),0)
        else: self.assertEqual(self.s.SDL_Init(0x2000),0)
        # Include the frontend's second controller-subsystem initialization.
        self.assertEqual(self.s.SDL_InitSubSystem(0x2000),0)
        self.index=self.s.SDL_JoystickAttachVirtualEx(C.byref(self.desc));self.assertGreaterEqual(self.index,0)

    def create_and_move(self,axes=4):
        self.handle=self.bridge.ww_test_create();self.assertTrue(self.handle)
        self.sample()  # attaches/repairs using production Controllers
        self.joy=self.s.SDL_JoystickOpen(self.index);self.assertTrue(self.joy)
        for axis,value in enumerate([12000,-15000,26000,-23000,17000,-18000][:axes]):
            self.assertEqual(self.s.SDL_JoystickSetVirtualAxis(self.joy,axis,value),0)
        self.assertEqual(self.s.SDL_JoystickSetVirtualButton(self.joy,12,1),0)
        return self.sample()

    def sample(self):
        values=(C.c_int*9)(); self.assertEqual(self.bridge.ww_test_sample(self.handle,values),0)
        return tuple(values)

    def log(self): return self.bridge.ww_test_log().decode()
    def mapping(self):
        p=self.s.SDL_GameControllerMapping(self.gc);self.assertTrue(p)
        text=C.string_at(p).decode();self.s.SDL_free(p);return text

    def test_reproduces_r2_silent_add_without_reopen(self):
        self.setup_device()
        self.gc=self.s.SDL_GameControllerOpen(self.index);self.assertTrue(self.gc)
        before=self.mapping();self.assertNotIn('rightx:',before)
        added=self.s.SDL_GameControllerAddMapping((before.rstrip(',')+',rightx:a2,righty:a3,').encode())
        self.assertEqual(added,1) # NEW specific entry, not the open generic record
        self.assertNotIn('rightx:',self.mapping())
        self.joy=self.s.SDL_JoystickOpen(self.index)
        self.s.SDL_JoystickSetVirtualAxis(self.joy,2,26000);self.s.SDL_JoystickSetVirtualAxis(self.joy,3,-23000)
        self.s.SDL_GameControllerUpdate()
        self.assertEqual(tuple(self.s.SDL_GameControllerGetAxis(self.gc,i) for i in (2,3)),(0,0))
        self.s.SDL_GameControllerClose(self.gc);self.gc=self.s.SDL_GameControllerOpen(self.index)
        self.s.SDL_GameControllerUpdate()
        self.assertIn('rightx:a2,',self.mapping())
        self.assertEqual(tuple(self.s.SDL_GameControllerGetAxis(self.gc,i) for i in (2,3)),(26000,-23000))

    def test_production_generic_crc_repair_and_gamecube_substick(self):
        self.setup_device();values=self.create_and_move()
        self.assertEqual(values[:4],(12000,-15000,26000,-23000))
        self.assertEqual(values[4] & (1<<8),1<<8);self.assertEqual(values[5:7],(1,1))
        self.assertEqual(values[7:9],(79,70))
        self.assertIn('camera bindings verified after reopen: rightx=a2, righty=a3',self.log())
        self.assertIn('rightx:a2,righty:a3,',self.log())

    def test_complete_mapping_before_open_workaround(self):
        self.setup_device(specific=True,extra='rightx:a2,righty:a3,')
        self.assertEqual(self.create_and_move()[:4],(12000,-15000,26000,-23000))
        self.assertNotIn('after reopen',self.log())

    def test_production_specific_record_update(self):
        self.setup_device(specific=True);self.assertEqual(self.create_and_move()[:4],(12000,-15000,26000,-23000))
        self.assertIn('camera bindings verified',self.log())

    def test_existing_mapping_preserved_without_reopen(self):
        self.setup_device(extra='rightx:a3~,righty:a2,');values=self.create_and_move()
        self.assertEqual(values[:4],(12000,-15000,22999,26000))
        self.assertNotIn('after reopen',self.log())

    def test_explicit_six_axis_override(self):
        self.setup_device(axes=6,x='a4',y='a5~');values=self.create_and_move(6)
        self.assertEqual(values[:4],(12000,-15000,17000,17999));self.assertEqual(values[5],1)
        self.assertIn('verified after reopen',self.log())

    def test_ambiguous_six_axes_untouched(self):
        self.setup_device(axes=6);self.assertEqual(self.create_and_move(6)[2:4],(0,0))
        self.assertNotIn('verified after reopen',self.log())

    def test_single_stick_untouched(self):
        self.setup_device(axes=2);self.assertEqual(self.create_and_move(2)[2:4],(0,0))
        self.assertNotIn('verified after reopen',self.log())

    def test_system_profile_retained(self):
        self.setup_device(profile='system');self.assertEqual(self.create_and_move()[2:4],(0,0))
        self.assertNotIn('verified after reopen',self.log())

    def test_partial_mapping_preserves_x_inversion(self):
        self.setup_device(extra='rightx:a2~,');self.assertEqual(self.create_and_move()[2:4],(-26001,-23000))
        self.assertIn('rightx=a2~, righty=a3',self.log())

    def test_success_is_not_claimed_when_sdl_priority_blocks(self):
        self.setup_device(specific=True,prepare=False);self.assertEqual(self.create_and_move()[2:4],(0,0))
        self.assertIn('camera mapping NOT verified after reopen',self.log())
        self.assertNotIn('camera bindings verified',self.log())

    def test_reconnect_and_repeated_samples(self):
        self.setup_device();self.assertEqual(self.create_and_move()[2:4],(26000,-23000))
        for _ in range(10): self.assertEqual(self.sample()[2:4],(26000,-23000))
        self.assertEqual(self.log().count('verified after reopen'),1)
        self.s.SDL_JoystickClose(self.joy);self.joy=None
        self.assertEqual(self.s.SDL_JoystickDetachVirtual(self.index),0)
        self.assertEqual(self.sample()[6],0)
        self.index=self.s.SDL_JoystickAttachVirtualEx(C.byref(self.desc));self.assertGreaterEqual(self.index,0)
        self.sample();self.joy=self.s.SDL_JoystickOpen(self.index)
        self.s.SDL_JoystickSetVirtualAxis(self.joy,2,-25000);self.s.SDL_JoystickSetVirtualAxis(self.joy,3,24000)
        self.assertEqual(self.sample()[2:4],(-25000,24000));self.assertEqual(self.sample()[5],1)

if __name__ == '__main__': unittest.main()
