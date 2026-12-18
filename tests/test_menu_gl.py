"""Production menu draw, real Mesa surfaceless GLES (not handheld/Gekko gameplay).
Requires host libEGL/libGL. Test-only C ABI declarations are never used by the port.
"""
import ctypes as C
import ctypes.util
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
ROOT = Path(__file__).resolve().parents[1]
class MenuGLTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('g++') or not C.util.find_library('EGL') or not C.util.find_library('GL'):
            raise unittest.SkipTest('real host EGL/GL runtime or compiler unavailable')
        cls.tmp=tempfile.TemporaryDirectory()
        cls.egl=C.CDLL(C.util.find_library('EGL'))
        cls.egl.eglGetProcAddress.argtypes=[C.c_char_p];cls.egl.eglGetProcAddress.restype=C.c_void_p
        def e(name,ret,*args):
            f=getattr(cls.egl,name);f.argtypes=list(args);f.restype=ret;return f
        cls.e=e
        p=cls.egl.eglGetProcAddress(b'eglGetPlatformDisplayEXT')
        if not p: raise unittest.SkipTest('EGL surfaceless extension unavailable')
        cls.display=C.CFUNCTYPE(C.c_void_p,C.c_uint,C.c_void_p,C.c_void_p)(p)(0x31DD,None,None)
        major=C.c_int();minor=C.c_int()
        if not e('eglInitialize',C.c_uint,C.c_void_p,C.c_void_p,C.c_void_p)(cls.display,C.byref(major),C.byref(minor)):
            raise unittest.SkipTest('host EGL cannot initialize a surfaceless display')
        assert e('eglBindAPI',C.c_uint,C.c_uint)(0x30A0) # EGL_OPENGL_ES_API
        attrs=(C.c_int*13)(0x3033,1,0x3040,0x40,0x3024,8,0x3023,8,0x3022,8,0x3021,8,0x3038)
        config=C.c_void_p();n=C.c_int()
        assert e('eglChooseConfig',C.c_uint,C.c_void_p,C.c_void_p,C.c_void_p,C.c_int,C.c_void_p)(cls.display,attrs,C.byref(config),1,C.byref(n)) and n.value
        pa=(C.c_int*5)(0x3057,640,0x3056,480,0x3038)
        cls.surface=e('eglCreatePbufferSurface',C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p)(cls.display,config,pa)
        ca=(C.c_int*3)(0x3098,3,0x3038)
        cls.context=e('eglCreateContext',C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p)(cls.display,config,None,ca)
        assert cls.surface and cls.context
        assert e('eglMakeCurrent',C.c_uint,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p)(cls.display,cls.surface,cls.surface,cls.context)
        cls.libpath=Path(cls.tmp.name)/'menu-test.so'
        cmd=['g++','-std=c++17','-shared','-fPIC','-O1','-pthread',str(ROOT/'src/ww_menu.cpp'),str(ROOT/'src/ww_menu_gl.cpp'),str(ROOT/'tests/support/menu_gl_bridge.cpp'),'-I'+str(ROOT/'src'),'-I'+str(ROOT/'vendor/starlet/include'),'-I'+str(ROOT/'tests/support/gles_abi'),'-Wl,-l:libGL.so.1','-o',str(cls.libpath)]
        subprocess.run(cmd,check=True,capture_output=True,text=True)
        cls.lib=C.CDLL(str(cls.libpath));cls.lib.test_menu_init.argtypes=[C.c_char_p,C.c_int]
        cls.lib.test_menu_button.argtypes=[C.c_uint]
        print('Menu GL smoke renderer:',cls.gl('glGetString',C.c_char_p,C.c_uint)(0x1F01).decode())
        print('Menu GL smoke version:',cls.gl('glGetString',C.c_char_p,C.c_uint)(0x1F02).decode())
    @classmethod
    def gl(cls,name,ret,*args):
        address=cls.egl.eglGetProcAddress(name.encode());assert address,name
        return C.CFUNCTYPE(ret,*args)(address)
    @classmethod
    def tearDownClass(cls):
        cls.e('eglMakeCurrent',C.c_uint,C.c_void_p,C.c_void_p,C.c_void_p,C.c_void_p)(cls.display,None,None,None)
        cls.e('eglDestroyContext',C.c_uint,C.c_void_p,C.c_void_p)(cls.display,cls.context)
        cls.e('eglDestroySurface',C.c_uint,C.c_void_p,C.c_void_p)(cls.display,cls.surface)
        cls.e('eglTerminate',C.c_uint,C.c_void_p)(cls.display)
        cls.tmp.cleanup()
    def setUp(self):
        self.gl('glBindFramebuffer',None,C.c_uint,C.c_uint)(0x8CA9,0)
        for cap in (0x0BE2,0x0B71,0x0B44,0x0B90,0x0C11,0x8C89,0x809E,0x80A0):self.gl('glDisable',None,C.c_uint)(cap)
        self.gl('glColorMask',None,C.c_ubyte,C.c_ubyte,C.c_ubyte,C.c_ubyte)(1,1,1,1)
        self.gl('glClearColor',None,C.c_float,C.c_float,C.c_float,C.c_float)(0,0,0,1)
        self.gl('glClear',None,C.c_uint)(0x4000)
        self.lib.test_menu_init(str(Path(self.tmp.name)/'menu.cfg').encode(),1)
    def pixels(self):
        data=(C.c_ubyte*(640*480*4))()
        self.gl('glReadPixels',None,C.c_int,C.c_int,C.c_int,C.c_int,C.c_uint,C.c_uint,C.c_void_p)(0,0,640,480,0x1908,0x1401,data)
        return bytes(data)
    def test_actual_shaders_and_menu_pixels(self):
        before=self.pixels();self.lib.test_menu_button(self.lib.test_menu_select());self.lib.test_menu_draw()
        after=self.pixels();self.assertNotEqual(before,after);self.assertTrue(self.lib.test_menu_enabled())
        self.assertEqual(self.gl('glGetError',C.c_uint)(),0)
        white=sum(1 for i in range(0,len(after),4) if after[i]>220 and after[i+1]>220 and after[i+2]>220)
        self.assertGreater(white,2000)
        out=os.environ.get('WW_MENU_SCREENSHOT_DIR')
        if out:
            from PIL import Image
            directory=Path(out);directory.mkdir(parents=True,exist_ok=True)
            Image.frombytes('RGBA',(640,480),after).transpose(Image.Transpose.FLIP_TOP_BOTTOM).save(directory/'menu-main.png')
            self.lib.test_menu_button(self.lib.test_menu_down());self.lib.test_menu_button(self.lib.test_menu_ok());self.lib.test_menu_draw()
            Image.frombytes('RGBA',(640,480),self.pixels()).transpose(Image.Transpose.FLIP_TOP_BOTTOM).save(directory/'menu-settings.png')
    def test_disabled_does_not_draw_or_capture(self):
        self.lib.test_menu_init(str(Path(self.tmp.name)/'disabled.cfg').encode(),0)
        before=self.pixels();self.lib.test_menu_button(self.lib.test_menu_select());self.lib.test_menu_draw()
        self.assertEqual(before,self.pixels());self.assertFalse(self.lib.test_menu_enabled())
    def test_state_restored(self):
        self.lib.test_menu_button(self.lib.test_menu_select())
        vao=C.c_uint();buffer=C.c_uint();fb=C.c_uint()
        self.gl('glGenVertexArrays',None,C.c_int,C.c_void_p)(1,C.byref(vao));self.gl('glBindVertexArray',None,C.c_uint)(vao)
        self.gl('glGenBuffers',None,C.c_int,C.c_void_p)(1,C.byref(buffer));self.gl('glBindBuffer',None,C.c_uint,C.c_uint)(0x8892,buffer)
        self.gl('glGenFramebuffers',None,C.c_int,C.c_void_p)(1,C.byref(fb));self.gl('glBindFramebuffer',None,C.c_uint,C.c_uint)(0x8CA9,fb)
        self.gl('glViewport',None,C.c_int,C.c_int,C.c_int,C.c_int)(4,5,123,234)
        self.gl('glColorMask',None,C.c_ubyte,C.c_ubyte,C.c_ubyte,C.c_ubyte)(1,0,1,0)
        caps=(0x0BE2,0x0B71,0x0B44,0x0B90,0x0C11,0x8C89,0x809E,0x80A0)
        for cap in caps[::2]:self.gl('glEnable',None,C.c_uint)(cap)
        self.lib.test_menu_draw()
        for token,expected in ((0x85B5,vao.value),(0x8894,buffer.value),(0x8CA6,fb.value),(0x8B8D,0)):
            value=C.c_int();self.gl('glGetIntegerv',None,C.c_uint,C.c_void_p)(token,C.byref(value));self.assertEqual(value.value,expected)
        v=(C.c_int*4)();self.gl('glGetIntegerv',None,C.c_uint,C.c_void_p)(0x0BA2,v);self.assertEqual(list(v),[4,5,123,234])
        b=(C.c_ubyte*4)();self.gl('glGetBooleanv',None,C.c_uint,C.c_void_p)(0x0C23,b);self.assertEqual(list(b),[1,0,1,0])
        for i,cap in enumerate(caps):self.assertEqual(bool(self.gl('glIsEnabled',C.c_ubyte,C.c_uint)(cap)),i%2==0)
        self.assertEqual(self.gl('glGetError',C.c_uint)(),0)
        self.gl('glBindFramebuffer',None,C.c_uint,C.c_uint)(0x8CA9,0)
        self.gl('glDeleteFramebuffers',None,C.c_int,C.c_void_p)(1,C.byref(fb));self.gl('glDeleteBuffers',None,C.c_int,C.c_void_p)(1,C.byref(buffer));self.gl('glDeleteVertexArrays',None,C.c_int,C.c_void_p)(1,C.byref(vao))
